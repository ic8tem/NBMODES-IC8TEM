/* The algorithms, source code, look-and-feel of WSJT-X and related
 * programs, and protocol specifications for the modes FSK441, FT8, JT4,
 * JT6M, JT9, JT65, JTMS, QRA64, ISCAT, MSK144, are Copyright © 2001-2017
 * by one or more of the following authors: Joseph Taylor, K1JT; Bill
 * Somerville, G4WJS; Steven Franke, K9AN; Nico Palermo, IV3NWV; Greg Beam,
 * KI7MT; Michael Black, W9MDB; Edson Pereira, PY2SDR; Philip Karn, KA9Q;
 * and other members of the WSJT Development Group.
 *
 * MSHV Decoder
 * Rewritten into C++ and modified by Hrisimir Hristov, LZ2HV 2015-2017
 * May be used under the terms of the GNU General Public License (GPL)
 */
#include "decoderms.h"
#include "../../lib/nbm_impulse_reject.hpp"   // IC8TEM-Claude (11/12, voce 210): scarto degli impulsi FSK441
#include "../mshv_thread_helper.h"   // IC8TEM-Claude (20/12, voce 545): pila dei thread di decodifica (Mac di DV6YDG)
#include <stdlib.h>//IC8TEM: explicit for clang/libc++ (OpenBSD, Windows ARM64)


#include <numeric>
using namespace std; // zaradi max(
static const double DEC_SAMPLE_RATE_11025 = 11025.0;
static const double DEC_SAMPLE_RATE_12000 = 12000.0;
//#include <QtGui>

DecoderMs::DecoderMs(QString p)//QObject *parent
//: QObject(parent)
{
    db_order_dirty = true;//IC8TEM deep search order	
	//ttt.start();
	//f2a.InitPlansAllStatic();//2.76.2 time = 182ms + destroy = 192ms
	//qDebug()<<ttt.elapsed();
    pomAll.initPomAll();//2.66 for pctile_shell in jt65 and pi4
    for (int i = 0; i <  MAXDUPMSGTHR; ++i)
    {
        dup_amsgs_thr[i] = "";
        dup_afs_thr[i]=0;
    }
    dup_camsgf_thr = 0;
    is_thrTime = false;

	ftmp = 0.0;//2.74
    s_thr_used = 1;
    HisGridLoc = "";
    s_nftx = 1200.0;
    s_nQSOProgress = 0;//default -> CQ LZ2HV KN23  for +AP
    s_lapon = false;   //default for +AP //
    //f_multi_answer_mod = false;
    //s_ncontest_ft8_2 = 0;
    /////////// FT4 ///////////////////////////////////////////////////////////
    DecFt4_0 = DecFt4_1 = DecFt4_2 = DecFt4_3 = DecFt4_4 = DecFt4_5 = nullptr;   // NBMODES-IC8TEM (T1)
    DecFt2_0 = DecFt2_1 = DecFt2_2 = DecFt2_3 = DecFt2_4 = DecFt2_5 = nullptr;
    /////////// FT8 ///////////////////////////////////////////////////////////
    //ft8 3 dec
    fromBufFt = false;
    id3decFt = 0;
    c_stat_ftb[0] = 0;
    c_stat_ftb[1] = 0;
    is_stat_ftb[0] = false;
    is_stat_ftb[1] = false;
    is_ftBuff = false;

    DecFt8_0 = DecFt8_1 = DecFt8_2 = DecFt8_3 = DecFt8_4 = DecFt8_5 = nullptr;   // NBMODES-IC8TEM (T1)
    /////////// END FT8 ///////////////////////////////////////////////////////////

    allq65 = false;
    DecQ65 = nullptr;    // NBMODES-IC8TEM (T1)
    nbm_q65_path_ = p;

    id_mshf = 0;
    f_dec_sfox = false;
    DecSFox = nullptr;   // NBMODES-IC8TEM (T1): creato solo quando serve, vedi nbmEnsureSubDecoders
    if (!nbm_lazy_subdecoders) nbmEnsureSubDecoders (-1);   // come MSHV: tutti subito

    /////////// PI4 ///////////////////////////////////////////////////////////
    first_pi4 = true;
    first_xcorpi4 = true;
    first_extractpi4 = true;
    off_mettab_pi4 = 130;//130
    first_interleavepi4 = true;
    nutc0_pi4 = -1;
    first_avgpi4 = true;
    nfreq0_pi4 = -999999.0;
    clearave_pi4 = false;
    count_use_avgs_pi4 = 0;
    count_saved_avgs_pi4 = 0;
    ///////////END PI4 ///////////////////////////////////////////////////////////
    ///// JT65ABC /////////////////////////////////
    //App_Path = app_path_65;
    TGen65 = new Gen65();
    TGen65->setup65();
    s_aggres_lev_ftd = 5;//def
    s_aggres_lev_deeps = 95;//def
    first_symspec65 = true;
    thresh0_jt65 = 0.0;
    dfref_jt65 = 0.0;
    nsave_jt65 = 0;
    width_jt65 = 0.0;
    s1_ofs_jt65 = 256+20;
    first_avg65 = true;
    first_subtract65 = true;
    //first_subtract65();
    s_avg_jt65 = false; //1.60 to bool by default start //16=avg
    s_deep_search_jt65 = false;//1.49
    clearave_jt65 = false;

    s_nfqso_all = 1270.46;
    s_max65_cand_for_dec = 4;// default
    s_f00 = 200.0;
    s_f01 = 3200.0;

    count_saved_avgs_1jt65 = 0;
    count_saved_avgs_2jt65 = 0;
    count_use_avgs_1jt65 = 0;
    count_use_avgs_2jt65 = 0;
    s_bVHF_jt65 = false;//1.60= def fsk441
    mycall0_jt65ap = "none";
    hiscall0_jt65ap = "none";
    hisgrid0_jt65ap = "none";
    //hint65 sega ne rabotiat kato seve no za naptrd ???
    //first_hint65 = true;
    //end hint65 sega ne rabotiat kato seve no za naptrd ???

    //first_filbig = true;
    ///// END JT65ABC /////////////////////////////////

    ////dftool_msk144////////////////
    s_list_rpt_msk.clear();
    prev_pt_msk = 0.0;
    ping_width_msk = 0.0;
    prev_ping_t_msk = 0.0;
    last_rpt_snr_msk = 0.0;
    one_end_ping_msk = false;
    is_new_rpt_msk = false;
    ss_msk144ms = false;
    //s_period_time = 30;

    last_ntol_msk144 = -1;
    last_df_msk144 = -1;
    ////end dftool_msk144////////////////
    ////dftool_msk40////////////////
    last_ntol_msk40 = -1;
    last_df_msk40 = -1;
    ////end dftool_msk40////////////////

    //My_Grid_Loc = "GRID";
    s_fopen = false;
    TGenMsk = new GenMsk(true);//f_dec_gen = dec=true gen=false
    //nfft0_jtmsk = 0;//jtmsk analytic_msk
    //zero_double_beg_count(h,0,(1024*1024));//jtmsk analytic_msk h[1024*1024];
    //only1_syncmsk  = true;
    ////jtmsk short///////
    //first_short = true;
    //nrxfreq0 = -1;
    ////jtmsk short///////
    ////msk144///////
    first_dec_msk = true;
    first_sq = true;
    s_HisCall = "NOCALL";    
    s_R1HisCall = "NOCALL";//for fr8 MA QSO Foxs
    s_R2HisCall = "NOCALL";//for fr8 MA QSO Foxs

    //s_ident_init_ldpc = -1;
    s_decoder_deep = 1;
    f_first_msk144 = false;

    for (int i = 0; i < HASH_CALLS_COUNT; i++)
    {
        hash_msk40_calls[i].hash = -101;
        hash_msk40_calls[i].calls="FALSE";
    }
    //qDebug()<<"HASH_CALLS_COUNT"<<HASH_CALLS_COUNT;

    //nfft0_msk144 = 0;//old analytic_msk

    ////// NEW analytic ////////////////////////////////////////////////////////////////
    s_msk144rxequal_s = false;  //1.31 default msk144/msk40
    s_msk144rxequal_d = false;   //1.31 default msk144/msk40
    s_msk_nb_mode = 0;//IC8TEM MSK144 noise tools
    s_msk_zap = false;
    s_msk_zap_reset = false;
    s_msk_nb_events = 0;

    nfft0_msk144_2 = 0;//new analytic_msk144_2
    pomAll.zero_double_beg_end(dpclast_msk144_2,0,3);
    dpclast_msk144_2[0]=1.0;//to reset in begining, for any case HV 1.32

    // IC8TEM-Claude T1 (4/12): prima qui si azzerava s_corrd (8,39 MB) e si riempiva s_corrs (4,19 MB) per ogni
    // DecoderMs, anche in FT8/FSK441/JTMS/ISCAT/JT6M che non li usano mai. Ora le tabelle si creano in setMode(0/12)
    // (nbmEnsureMskTables + analytic_msk144_2_init_s_corrs_full dopo DEC_SAMPLE_RATE). Idem per gli array JT65.
    h_msk144_2 = s_corrs = s_corrd = nullptr;
    nbm_msk_s_corrs_ok_ = false;
    s1save_jt65_ = nullptr;
    s3save_jt65_ = nullptr;
    cw_jt65 = nullptr;
    s_zap_count = 0;   // IC8TEM-Claude T1 (4/12): esplicito, ora che s_zap_in/s_zap_dat sono di 31 s
    //pomAll.zero_double_comp_beg_end(s_corrd,0,524300);//decoderms.h max 524500 need for auto decode 30s=524288
    //analytic_msk144_2_init_s_corrs_full();
    //zero_double_beg_end(spclast_msk144_2,0,3);
    //zero_double_comp_beg_end(s_corrs,0,524300);//decoderms.h max 524500 need for auto decode 30s=524288
    //zero_double_beg_end(saclast_msk144_2,0,5);
    //saclast_msk144_2[0]=1.0; //data saclast/1.0,0.0,0.0,0.0,0.0/
    ////// END NEW analytic /////////////////////////////////////////////////////

    s_f_rtd = false;
    s_end_rtd = true;
    first_rtd_msk = true;
    rtd_dupe_cou = 0;
    rtd_dupe_pos = 0.0;

    ////msk144///////
    ////msk40///////
    f_first_msk40 = false;
    ////msk40///////

    s_mode = 2;//HV important set to default mode fsk441
    DEC_SAMPLE_RATE = DEC_SAMPLE_RATE_11025;//HV important set to default mode fsk441 sample rate

    s_MyCall = "NOT__EXIST";
    s_MyBaseCall = "NOT__EXIST";
    s_HisBaseCall = "NOT__EXIST";
    a1_ = 0.0;
    a2_ = 0.0;
    a3_ = 0.0;
    a4_ = 0.0;
    G_MinSigdB = 1;//HV important set to default mode fsk441
    G_DfTolerance = 400;//HV important set to default mode fsk441
    G_ShOpt = false;//for msk32 and my be jtmsk_short
    G_SwlOpt = false;//1.31 default
    s_nzap = false;//ZAP
    thred_busy = false;
    s_time = "000000";
    s_time_last = "000001";
    s_static_dat_count = 0;// for thread decode
    s_mousebutton = 0;//mousebutton Left=1, Right=3 fullfile=0 rtd=2
    twopi=8.0*atan(1.0);
    pi=4.0*atan(1.0);

    jtms_dfx = 0.0;
    s_basevb =0.0;
    setupms();

    //setup fsk441
    //short itone[84];
    only1_s_mode = 0;
    for (int i = 0; i<84; i++)
    {
        itone_s_fsk[i]=0;
    }

    char c[1] = {' '};
    ndits_s = abc441(c,1,itone_s_fsk);
    //gen441(itone,ndits_s,cfrag_s);
    f_back_color = false;
    //qDebug()<<"CREATE";
}
DecoderMs::~DecoderMs()
{
    //qDebug()<<"DELETE";
    // IC8TEM-Claude T1 (4/12): libera solo le tabelle MSK144/JT65 diventate allocazioni separate (prima erano
    // dentro l'oggetto e sparivano con lui).
    // IC8TEM-Claude (11/12, voce 180 = T1 #9, piano T1 secondo giro): prima i sotto-decoder (FT8/FT4/FT2 ~19 MB
    // ciascuno, Q65, SuperFox) e i generatori Gen65/GenMsk creati con new restavano in memoria per sempre: ogni
    // MshvEngine::release () (display MS che torna su MSK144 col solo WSJT-X, fase tardiva FT8 -> FT4) li perdeva.
    // Si liberano qui. Chi distrugge un DecoderMs deve farlo a thread fermo (MshvEngine::release aspetta
    // nbmThreadBusy () == false); per gli altri (strumenti, prove) si aspetta qui al massimo 5 s e, se il thread
    // gira ancora, i sotto-decoder restano in memoria (meglio una perdita che un crash nel thread).
    for (int i = 0; i < 250 && (thred_busy || nbm_live_threads_.load() > 0); ++i) usleep(20000);   // voce 551: anche i thread vivi
    bool const nbm_can_free_sub = !thred_busy && nbm_live_threads_.load() == 0;
    // IC8TEM-Claude (4/12, T1 misura): una riga nel verboso con cio' che si libera davvero
    if (nbm_log)
    {
        QStringList freed;
        // IC8TEM-Claude (11/12, voce 180): anche i sotto-decoder, con la dimensione fissa degli oggetti
        double sub = 0.0;
        for (DecoderFt8 * p : {DecFt8_0, DecFt8_1, DecFt8_2, DecFt8_3, DecFt8_4, DecFt8_5}) if (p) sub += sizeof(DecoderFt8);
        for (DecoderFt4 * p : {DecFt4_0, DecFt4_1, DecFt4_2, DecFt4_3, DecFt4_4, DecFt4_5}) if (p) sub += sizeof(DecoderFt4);
        for (DecoderFt2 * p : {DecFt2_0, DecFt2_1, DecFt2_2, DecFt2_3, DecFt2_4, DecFt2_5}) if (p) sub += sizeof(DecoderFt2);
        if (DecQ65) sub += sizeof(DecoderQ65);
        if (DecSFox) sub += sizeof(DecoderSFox);
        sub += sizeof(Gen65) + sizeof(GenMsk);
        if (nbm_can_free_sub)
            freed << QString("sotto-decoder e generatori (%1 MB)").arg(sub/1048576.0,0,'f',1);
        else
            freed << QString("NON i sotto-decoder (%1 MB): thread ancora occupato dopo 5 s").arg(sub/1048576.0,0,'f',1);
        if (h_msk144_2 || s_corrs || s_corrd)
            freed << QString("tabelle MSK144 (%1 MB)").arg(3.0*sizeof(double complex)*524500/1048576.0,0,'f',1);
        if (s1save_jt65_ || s3save_jt65_ || cw_jt65)
            freed << QString("array JT65 (%1 MB)").arg((64.0*sizeof(*s1save_jt65_)+64.0*sizeof(*s3save_jt65_)
                                                        +721000.0*sizeof(double complex))/1048576.0,0,'f',1);
        if (!freed.isEmpty()) nbm_log("T1 MSHV: liberati " + freed.join(", "));
    }
    free(h_msk144_2);
    free(s_corrs);
    free(s_corrd);
    free(s1save_jt65_);
    free(s3save_jt65_);
    free(cw_jt65);
    if (!nbm_can_free_sub) return;
    // IC8TEM-Claude (11/12, voce 180 = T1 #9): sotto-decoder e generatori (vedi sopra)
    for (DecoderFt8 * p : {DecFt8_0, DecFt8_1, DecFt8_2, DecFt8_3, DecFt8_4, DecFt8_5}) delete p;
    for (DecoderFt4 * p : {DecFt4_0, DecFt4_1, DecFt4_2, DecFt4_3, DecFt4_4, DecFt4_5}) delete p;
    for (DecoderFt2 * p : {DecFt2_0, DecFt2_1, DecFt2_2, DecFt2_3, DecFt2_4, DecFt2_5}) delete p;
    delete DecQ65;
    delete DecSFox;
    delete TGen65;
    delete TGenMsk;
}
// IC8TEM-Claude T1 (4/12): tabelle MSK144 create solo quando serve (prima: 12,6 MB scritti nel costruttore di
// ogni DecoderMs, 25,2 MB prenotati). Chiamata da setMode(0/12) PRIMA di cambiare s_mode, cosi' il thread di
// decodifica non puo' entrare nel ramo MSK senza tabelle. Non si liberano al cambio modo: un thread MSK ancora
// in corsa potrebbe leggerle (stesso criterio dei sotto-decoder).
void DecoderMs::nbmEnsureMskTables()
{
    if (h_msk144_2 && s_corrs && s_corrd) return;
    if (!h_msk144_2) h_msk144_2 = (double complex*)malloc(sizeof(double complex)*524500);
    if (!s_corrs) s_corrs = (double complex*)malloc(sizeof(double complex)*524500);
    if (!s_corrd)
    {
        s_corrd = (double complex*)malloc(sizeof(double complex)*524500);
        if (s_corrd) pomAll.zero_double_comp_beg_end(s_corrd,0,524300);//come il vecchio costruttore
    }
    nfft0_msk144_2 = 0;   // h_msk144_2 nuova: va ricalcolata al primo analytic_msk144_2 (era gia' 0)
    // IC8TEM-Claude (4/12, T1 misura): solo alla creazione (il ritorno sopra evita le ripetizioni)
    if (nbm_log)
        nbm_log(QString("T1 MSHV: create tabelle MSK144 (%1 MB prenotati, %2)")
                .arg(3.0*sizeof(double complex)*524500/1048576.0,0,'f',1)
                .arg(h_msk144_2 && s_corrs && s_corrd ? "ok" : "ALLOCAZIONE FALLITA"));
}
// IC8TEM-Claude T1 (4/12): array della media/sottrazione JT65 (49,2 MB prenotati) solo per s_mode 7/8/9.
// calloc = memoria a zero come i vecchi membri (pagine nuove del sistema), senza toccarla subito.
void DecoderMs::nbmEnsureJt65Arrays()
{
    if (s1save_jt65_ && s3save_jt65_ && cw_jt65) return;   // IC8TEM-Claude (4/12, T1 misura): gia' creati, niente log
    if (!s1save_jt65_) s1save_jt65_ = (double (*)[126][512+40])calloc(64,sizeof(*s1save_jt65_));
    if (!s3save_jt65_) s3save_jt65_ = (double (*)[63][64])calloc(64,sizeof(*s3save_jt65_));
    if (!cw_jt65) cw_jt65 = (double complex*)calloc(721000,sizeof(double complex));
    // IC8TEM-Claude (4/12, T1 misura): solo alla creazione
    if (nbm_log)
        nbm_log(QString("T1 MSHV: creati array JT65 (%1 MB prenotati, %2)")
                .arg((64.0*sizeof(*s1save_jt65_)+64.0*sizeof(*s3save_jt65_)+721000.0*sizeof(double complex))/1048576.0,0,'f',1)
                .arg(s1save_jt65_ && s3save_jt65_ && cw_jt65 ? "ok" : "ALLOCAZIONE FALLITA"));
}
void DecoderMs::SetMaxDrift(bool f)
{
    { if (DecQ65) DecQ65->SetMaxDrift(f); }
}
void DecoderMs::AutoClrAvgChanged(bool f)
{
    { if (DecQ65) DecQ65->AutoClrAvgChanged(f); }
}
void DecoderMs::SetClearAvgQ65()
{
    { if (DecQ65) DecQ65->SetClearAvgQ65(); }
}
void DecoderMs::SetQ65Pileup(bool f)//IC8TEM v34
{
    { if (DecQ65) DecQ65->SetStQ65Pileup(f); }
}
void DecoderMs::RequestQ65PileupList()//IC8TEM v34
{
    { if (DecQ65) DecQ65->RequestPileupList(); }
}
void DecoderMs::RemoveQ65PileupCaller(QString c)//IC8TEM v34
{
    { if (DecQ65) DecQ65->RemovePileupCaller(c); }
}
void DecoderMs::EraseQ65PileupCallers()//IC8TEM v34
{
    { if (DecQ65) DecQ65->ErasePileupCallers(); }
}
void DecoderMs::SetPerodTime(int i)
{
    { if (DecQ65) DecQ65->SetPeriod(i); }
}
void DecoderMs::SetMsh(uint8_t id)
{
	 id_mshf = id;//printf("TX s_msf=%d\n",s_msf);
}
void DecoderMs::Decode3intFt(bool f)//2.39 remm
{
    { if (DecFt8_0) DecFt8_0->Decode3intFt(f); }//2.39 remm
}
void DecoderMs::SetVarDecodeFtPar(bool f,int dcyc,int dsens)
{
	{ if (DecFt8_0) DecFt8_0->SetVarDecodeFtPar(f,dcyc,dsens); }
}
void DecoderMs::SetMAMCalls(QStringList ls)
{
    { if (DecFt4_0) DecFt4_0->SetMAMCalls(ls); }// static no need more
    { if (DecFt2_0) DecFt2_0->SetMAMCalls(ls); }
}
void DecoderMs::SetTxFreq(double f)
{
    s_nftx = f;
    { if (DecFt8_0) DecFt8_0->SetStTxFreq(f); }
    { if (DecFt4_0) DecFt4_0->SetStTxFreq(f); }
    { if (DecFt2_0) DecFt2_0->SetStTxFreq(f); }
    { if (DecQ65) DecQ65->SetTxFreq(f); }
    { if (DecSFox) DecSFox->SetTxFreq(f); }
}
void DecoderMs::SetDecAftEMEDelay(bool f)
{
    { if (DecQ65) DecQ65->SetDecAftEMEDelay(f); }
}
void DecoderMs::SetQSOProgress(int i)
{
    if (i==5 || i==6) s_nQSOProgress = 0;        
    else s_nQSOProgress = i+1; //MSHV +1  CQ LZ2HV 237 for +AP
	int nlasttx = i+1;
	if (i==5 || i==6) nlasttx=6;    
    { if (DecFt8_0) DecFt8_0->SetStQSOProgress(s_nQSOProgress,nlasttx); }//2.51 i=error
    { if (DecFt4_0) DecFt4_0->SetStQSOProgress(s_nQSOProgress); }//2.51 i=error
    { if (DecFt2_0) DecFt2_0->SetStQSOProgress(s_nQSOProgress); }//2.51 i=error
    { if (DecQ65) DecQ65->SetStQSOProgress(s_nQSOProgress); }//2.51 i=error       
        /*!nlasttx  last TX message
    !  0       Tx was halted
    !  1      AA1AA BB1BB PL35
    !  2      AA1AA BB1BB -15
    !  3      AA1AA BB1BB R-15
    !  4      AA1AA BB1BB RRR/RR73
    !  5      AA1AA BB1BB 73
    !  6      CQ BB1BB PL35*/
    
    //qDebug()<<"i="<<i<<"QSOProgress="<<s_nQSOProgress;
    /*
    1  call mycall kn23
    2  call mycall +00
    3  call mycall r+00
    4  call mycall rrr
    5  call mycall 73
    0  cq mycall kn23    //1.70=0 1.60=0
    0  cq qrg mycall +MSHV
      CALLING,      0
      REPLYING,     1
      REPORT,       2
      ROGER_REPORT, 3
      ROGERS,       4
      SIGNOFF       5
    */
}
void DecoderMs::SetFreqGlobal(QString s)//2.76.5
{
	{ if (DecFt8_0) DecFt8_0->SetFreqGlobal(s); } //qDebug()<<s;
}
void DecoderMs::SetMultiAnswerMod(bool f)
{
    { if (DecFt8_0) DecFt8_0->SetStMultiAnswerMod(f); }
    { if (DecFt4_0) DecFt4_0->SetStMultiAnswerMod(f); } //qDebug()<<"f_multi_answer_mod="<<f;
    { if (DecFt2_0) DecFt2_0->SetStMultiAnswerMod(f); } //qDebug()<<"f_multi_answer_mod="<<f;
    { if (DecQ65) DecQ65->SetStMultiAnswerMod(f); }
}
void DecoderMs::SetThrLevel(int i)//0=1 1=th/2 2=all
{
    s_thr_used = i;
    if (s_thr_used<1) s_thr_used = 1;
    if (s_thr_used>6) s_thr_used = 6;
    //f2a.DestroyPlansAll(true);
    //qDebug()<<s_thr_used;
}
void DecoderMs::SetApDecode(bool f)
{
    s_lapon = f;//Ap decoding ?
    { if (DecFt8_0) DecFt8_0->SetStApDecode(f); }
    { if (DecFt4_0) DecFt4_0->SetStApDecode(f); }// only in mshv
    { if (DecFt2_0) DecFt2_0->SetStApDecode(f); }// only in mshv
    { if (DecQ65) DecQ65->SetStApDecode(f); }// only in mshv
    //qDebug()<<"ft8 s_lapon="<<s_lapon;
}
void DecoderMs::SetDecoderDeep(int d)
{
    s_decoder_deep = d;
    { if (DecFt8_0) DecFt8_0->SetStDecoderDeep(d); }
    { if (DecFt4_0) DecFt4_0->SetStDecoderDeep(d); }
    { if (DecFt2_0) DecFt2_0->SetStDecoderDeep(d); }
    { if (DecQ65) DecQ65->SetStDecoderDeep(d); }  //qDebug()<<"s_decoder_deep="<<s_decoder_deep;
}
void DecoderMs::SetSingleDecQ65(bool f)
{
    { if (DecQ65) DecQ65->SetSingleDecQ65(f); }
}
QString DecoderMs::CharToQString(char* ch, int count)
{
    QString s;
    for (int j = 0; j<count; j++) s.append(ch[j]);
    return s;
}
QString DecoderMs::FormatFoldMsg(QString str)
{
    //str = "HWY   LZ2HV    SP9 ";//<-towa e problem na parvia na4in
    QString s;
    int beg = 0;
    int end;
    for (beg = 0; beg<str.count(); beg++)
    {
        if (str.at(beg)==' ')
            break;
    }
    for (end = str.count()-1; end>=0; end--)
    {
        if (str.at(end)==' ')
            break;
    }
    //qDebug()<<beg<<end<<str.count();
    if (beg==0 || end==str.count()-1 || beg==str.count()) s = str;
    else
    {
        s.append(str.midRef((end+1),(str.count()-(end+1))));    //qDebug()<<"2="<<s<<end+1;
        s.append(str.midRef(0,beg));                            //qDebug()<<"3="<<s<<beg;
        s.append(str.midRef(beg,(end-beg+1)));                  //qDebug()<<"4="<<s<<beg<<end;
    }
    return s;
}
QString DecoderMs::AlignMsgSpecWord(QString msg,QString word, bool &f_align)
{
    QString s;
    int beg = 0;
    //int end = 0;
    bool f_start_str = false;

    for (int i = 0; i<msg.count(); i++)
    {
        if (msg.at(i) != ' ' && !f_start_str)
        {
            f_start_str = true;
            beg = i;
        }

        if (f_start_str)
        {
            if (msg.at(i) == ' ' || i==msg.count()-1)
            {
                int end;
                if (i==msg.count()-1 && msg.at(i) != ' ')
                    end = i+1;
                else
                    end = i;

                //qDebug()<<msg.mid(beg,end-beg);
                if (msg.mid(beg,end-beg)==word)
                {
                    s.prepend(" ");
                    s.prepend(msg.mid(beg,(msg.count()-beg)));
                    f_align = true;
                    return s;
                }
                else
                {
                    f_start_str = false;
                    s.append(msg.midRef(beg,(end-beg)));
                    s.append(" ");
                    //qDebug()<<s;
                }
            }
        }
    }
    return s;
}
QString DecoderMs::RemBegEndWSpaces(QString str)
{
    QString s;
    /*int msg_count = 0;//2.64 stop
    for (msg_count = str.count()-1; msg_count>=0; msg_count--)
    {
        if (str.at(msg_count)!=' ')
            break;
    }
    s = str.mid(0,msg_count+1);
    msg_count = 0;
    for (msg_count = 0; msg_count<s.count(); msg_count++)
    {
        if (s.at(msg_count)!=' ')
            break;
    }
    s = s.mid(msg_count,(s.count()-msg_count));*/
    s = str.trimmed();
    return s;
}
QString DecoderMs::RemWSpacesInside(QString s)
{
    for (int i = 0; i<s.count(); i++)
        s.replace("  "," ");
    return s;
}
QString DecoderMs::FormatLongMsg(QString msg,int max_count_msg)
{
    int part = max_count_msg;
    msg = RemWSpacesInside(msg);
    msg = RemBegEndWSpaces(msg);
c222:
    if (msg.count()>part)
    {
        int pouse = msg.lastIndexOf(" ",part);
        int pouse_n = msg.lastIndexOf("\n",part);
        if (pouse<=pouse_n) pouse=-1;
        //qDebug()<<"pouse="<<pouse<<"part="<<part<<msg_out[pouse-1];
        if (pouse==-1)// ako niama nikade pauza ina4e bezkraen cikal
        {
            pouse=part;
            msg.insert(pouse,"\n");
            part=(pouse+1) + max_count_msg;
            //qDebug()<<"NOPOUSE";
        }
        else
        {
            msg.replace(pouse,1,"\n");// ne oveli4awa count \n
            part=(pouse+0) + max_count_msg;
        }
        goto c222;
    }
    return msg;
}
void DecoderMs::SetWords(QStringList lst,int cont_cq,int cont_type)
{
    //from here for cqstr in ft4
    if (!lst.at(0).isEmpty())
    {
        s_MyCall = lst.at(0);//for jtms
        //no need static dec hash array TGenFt8->save_hash_call_my_his_r1_r2(s_MyCall,0);//0=my 1=his 2=r1 3=r2
        TGenMsk->save_hash_call_my_his_r1_r2(s_MyCall,0);
    }
    else s_MyCall = "NOT__EXIST";

    if (!lst.at(1).isEmpty()) s_MyBaseCall = lst.at(1);//for ft8 ap, jt65 ap
    else s_MyBaseCall = "NOT__EXIST";

    // Activity Type                id	type	dec-id       dec-type	dec-cq
    //"Standard"					0	0		0 = CQ		 0			0
    //"EU RSQ And Serial Number"	1	NONE	1  NONE		 NONE		NONE
    //"NA VHF Contest"				2	2		2  CQ TEST	 1			3 = CQ TEST
    //"EU VHF Contest"				3 	3		3  CQ TEST	 2			3 = CQ TEST
    //"ARRL Field Day"				4	4		4  CQ FD	 3			2 = CQ FD
    //"ARRL Inter. Digital Contest"	5	2		5  CQ TEST   1 			3 = CQ TEST
    //"WW Digi DX Contest"			6	2		6  CQ WW	 1			4 = CQ WW
    //"FT4 DX Contest"				7	2		7  CQ WW	 1			4 = CQ WW
    //"FT8 DX Contest"				8	2		8  CQ WW	 1			4 = CQ WW
    //"FT Roundup Contest"			9	5		9  CQ RU	 4			1 = CQ RU
    //"Bucuresti Digital Contest"	10 	5		10 CQ BU 	 4			5 = CQ BU
    //"FT4 SPRINT Fast Training"	11 	5		11 CQ FT 	 4			6 = CQ FT
    //"PRO DIGI Contest"			12  5		12 CQ PDC 	 4			7 = CQ PDC
    //"CQ WW VHF Contest"			13	2		13 CQ TEST	 1			3 = CQ TEST
    //"Q65 Pileup" or "Pileup"		14	2		14 CQ 		 1			0 = CQ
    //"NCCC Sprint"					15	2		15 CQ NCCC	 1			8 = CQ NCCC
    //"ARRL Inter. EME Contest"		16	6		16 CQ 		 0			0 = CQ
    //"FT Challenge"				17  6       17 CQ FTC    0          9 = CQ FTC

    { if (DecFt8_0) DecFt8_0->SetStWords(s_MyCall,s_MyBaseCall,cont_cq,cont_type,lst.at(2)); }
    { if (DecFt4_0) DecFt4_0->SetStWords(s_MyCall,s_MyBaseCall,cont_cq,cont_type,lst.at(2)); }
    { if (DecFt2_0) DecFt2_0->SetStWords(s_MyCall,s_MyBaseCall,cont_cq,cont_type,lst.at(2)); }
    { if (DecQ65) DecQ65->SetStWords(s_MyCall,s_MyBaseCall,cont_cq,cont_type,lst.at(2)); }
    //qDebug()<<"CQ="<<cont_cq<<"type="<<cont_type<<lst.at(2);
}
void DecoderMs::SetRxFreqF0F1(double frq,double f00,double f01)
{
    s_nfqso_all = frq;
    s_f00 = f00;
    s_f01 = f01; //qDebug()<<"START="<<(int)s_f00<<"RX="<<(int)s_nfqso_all<<"STOP="<<(int)s_f01;
}
void DecoderMs::SetDfSdb(int sdb,int df)
{
    G_MinSigdB = sdb;
    G_DfTolerance = df; //qDebug()<<"DF="<<G_DfTolerance;
}
void DecoderMs::SetZap(bool f)
{
    s_nzap = f; //qDebug()<<s_nzap;
}
void DecoderMs::setBand(int ident)//2.76.7 for reset ap7
{
	static int prev_band = -1;
	if (prev_band==ident) return;
	prev_band=ident;
	uint8_t iu8 = (uint8_t)prev_band;
	{ if (DecFt2_0) DecFt2_0->SetBandChangedStaticAll(iu8); } //qDebug()<<"BandChenged="<<ident;
	{ if (DecFt4_0) DecFt4_0->SetBandChangedStaticAll(iu8); }
	{ if (DecFt8_0) DecFt8_0->SetBandChangedStaticAll(iu8); }
}
// NBMODES-IC8TEM (T1): i sotto-decoder FT8 (6 x ~19 MB toccati nel costruttore), FT4, FT2, Q65 e SuperFox
// si creano solo per i modi che li usano quando nbm_lazy_subdecoders e' vero (MshvEngine di NBMODES).
bool DecoderMs::nbm_lazy_subdecoders = false;
void (*DecoderMs::nbm_log)(QString const&) = nullptr;   // IC8TEM-Claude (4/12, T1 misura): impostata da MshvEngine
int DecoderMs::nbm_fsk_min_width_ms = 40;   // IC8TEM-Claude (10/12, voce 110): come MSHV
bool DecoderMs::nbm_fsk_partial = false;
double DecoderMs::nbm_fsk_partial_max_s = 0.12;
int DecoderMs::nbm_fsk_stats[6] = {0, 0, 0, 0, 0, 0};
bool DecoderMs::nbm_fsk_accum = true;   // IC8TEM-Claude (10/12, voce 150)
double DecoderMs::nbm_fsk_accum_ccf_min = 1.5;
int DecoderMs::nbm_fsk_accum_stats[4] = {0, 0, 0, 0};
bool DecoderMs::nbm_fsk_impulse_reject = false;   // IC8TEM-Claude (11/12, voce 210): lo imposta MshvEngine
int DecoderMs::nbm_fsk_impulses = 0;

void DecoderMs::nbmEnsureSubDecoders (int ident, bool extra)
{
    bool const all = ident < 0;
    // IC8TEM-Claude T1 (4/12): prima con FT8 si creavano DecFt8_0..5 + DecSFox (~110 MB prenotati, ~27 MB veri)
    // ma con s_thr_used=1 (nessuno chiama SetThrLevel) gira solo DecFt8_0. Ora i decoder 1-5 si creano solo se
    // servono i thread (s_thr_used>1) e SuperFox solo se SetMsh>0, e soltanto da SetDecode (extra=true) dopo il
    // controllo thred_busy: nessun thread di questo decoder sta leggendo i puntatori mentre vengono scritti.
    // Con all (MSHV classico, strumenti di prova) si crea tutto subito come prima.
    bool const thr = all || (extra && s_thr_used > 1);
    QStringList nbm_made;   // IC8TEM-Claude (4/12, T1 misura): cosa si crea qui, per il log verboso
    if ((all || ident == 13) && !DecFt4_0)
    {
    DecFt4_0 = new DecoderFt4(0);
    nbm_made << QString("FT4 thread 0 (%1 MB)").arg(sizeof(DecoderFt4)/1048576.0,0,'f',1);   // IC8TEM-Claude (4/12, T1 misura)
    connect(DecFt4_0, SIGNAL(EmitDecodetTextFt(QStringList)), this, SLOT(SetDecodetTextFtQ65(QStringList)));
    connect(DecFt4_0, SIGNAL(EmitBackColor()), this, SLOT(ThrSetBackColor()));
    }
    if ((all || ident == 13) && thr && !DecFt4_1)   // IC8TEM-Claude T1 (4/12): thread 1-5 solo se usati
    {
    DecFt4_1 = new DecoderFt4(1);
    nbm_made << QString("FT4 thread 1-5 (%1 MB)").arg(5*sizeof(DecoderFt4)/1048576.0,0,'f',1);   // IC8TEM-Claude (4/12, T1 misura)
    connect(DecFt4_1, SIGNAL(EmitDecodetTextFt(QStringList)), this, SLOT(SetDecodetTextFtQ65(QStringList)));
    connect(DecFt4_1, SIGNAL(EmitBackColor()), this, SLOT(ThrSetBackColor()));
    DecFt4_2 = new DecoderFt4(2);
    connect(DecFt4_2, SIGNAL(EmitDecodetTextFt(QStringList)), this, SLOT(SetDecodetTextFtQ65(QStringList)));
    connect(DecFt4_2, SIGNAL(EmitBackColor()), this, SLOT(ThrSetBackColor()));
    DecFt4_3 = new DecoderFt4(3);
    connect(DecFt4_3, SIGNAL(EmitDecodetTextFt(QStringList)), this, SLOT(SetDecodetTextFtQ65(QStringList)));
    connect(DecFt4_3, SIGNAL(EmitBackColor()), this, SLOT(ThrSetBackColor()));
    DecFt4_4 = new DecoderFt4(4);
    connect(DecFt4_4, SIGNAL(EmitDecodetTextFt(QStringList)), this, SLOT(SetDecodetTextFtQ65(QStringList)));
    connect(DecFt4_4, SIGNAL(EmitBackColor()), this, SLOT(ThrSetBackColor()));
    DecFt4_5 = new DecoderFt4(5);
    connect(DecFt4_5, SIGNAL(EmitDecodetTextFt(QStringList)), this, SLOT(SetDecodetTextFtQ65(QStringList)));
    connect(DecFt4_5, SIGNAL(EmitBackColor()), this, SLOT(ThrSetBackColor()));
    }
    if ((all || ident == 18) && !DecFt2_0)
    {
    DecFt2_0 = new DecoderFt2(0);
    nbm_made << QString("FT2 thread 0 (%1 MB)").arg(sizeof(DecoderFt2)/1048576.0,0,'f',1);   // IC8TEM-Claude (4/12, T1 misura)
    connect(DecFt2_0, SIGNAL(EmitDecodetTextFt(QStringList)), this, SLOT(SetDecodetTextFtQ65(QStringList)));
    connect(DecFt2_0, SIGNAL(EmitBackColor()), this, SLOT(ThrSetBackColor()));
    }
    if ((all || ident == 18) && thr && !DecFt2_1)   // IC8TEM-Claude T1 (4/12): thread 1-5 solo se usati
    {
    DecFt2_1 = new DecoderFt2(1);
    nbm_made << QString("FT2 thread 1-5 (%1 MB)").arg(5*sizeof(DecoderFt2)/1048576.0,0,'f',1);   // IC8TEM-Claude (4/12, T1 misura)
    connect(DecFt2_1, SIGNAL(EmitDecodetTextFt(QStringList)), this, SLOT(SetDecodetTextFtQ65(QStringList)));
    connect(DecFt2_1, SIGNAL(EmitBackColor()), this, SLOT(ThrSetBackColor()));
    DecFt2_2 = new DecoderFt2(2);
    connect(DecFt2_2, SIGNAL(EmitDecodetTextFt(QStringList)), this, SLOT(SetDecodetTextFtQ65(QStringList)));
    connect(DecFt2_2, SIGNAL(EmitBackColor()), this, SLOT(ThrSetBackColor()));
    DecFt2_3 = new DecoderFt2(3);
    connect(DecFt2_3, SIGNAL(EmitDecodetTextFt(QStringList)), this, SLOT(SetDecodetTextFtQ65(QStringList)));
    connect(DecFt2_3, SIGNAL(EmitBackColor()), this, SLOT(ThrSetBackColor())); 
    DecFt2_4 = new DecoderFt2(4);
    connect(DecFt2_4, SIGNAL(EmitDecodetTextFt(QStringList)), this, SLOT(SetDecodetTextFtQ65(QStringList)));
    connect(DecFt2_4, SIGNAL(EmitBackColor()), this, SLOT(ThrSetBackColor()));
    DecFt2_5 = new DecoderFt2(5);
    connect(DecFt2_5, SIGNAL(EmitDecodetTextFt(QStringList)), this, SLOT(SetDecodetTextFtQ65(QStringList)));
    connect(DecFt2_5, SIGNAL(EmitBackColor()), this, SLOT(ThrSetBackColor())); 
    }
    if ((all || ident == 11) && !DecFt8_0)
    {
    DecFt8_0 = new DecoderFt8(0);
    nbm_made << QString("FT8 thread 0 (%1 MB)").arg(sizeof(DecoderFt8)/1048576.0,0,'f',1);   // IC8TEM-Claude (4/12, T1 misura)
    connect(DecFt8_0, SIGNAL(EmitDecodetTextFt(QStringList)), this, SLOT(SetDecodetTextFtQ65(QStringList)));
    connect(DecFt8_0, SIGNAL(EmitBackColor()), this, SLOT(ThrSetBackColor()));
    }
    if ((all || ident == 11) && thr && !DecFt8_1)   // IC8TEM-Claude T1 (4/12): thread 1-5 solo se usati
    {
    DecFt8_1 = new DecoderFt8(1);
    nbm_made << QString("FT8 thread 1-5 (%1 MB)").arg(5*sizeof(DecoderFt8)/1048576.0,0,'f',1);   // IC8TEM-Claude (4/12, T1 misura)
    connect(DecFt8_1, SIGNAL(EmitDecodetTextFt(QStringList)), this, SLOT(SetDecodetTextFtQ65(QStringList)));
    connect(DecFt8_1, SIGNAL(EmitBackColor()), this, SLOT(ThrSetBackColor()));
    DecFt8_2 = new DecoderFt8(2);
    connect(DecFt8_2, SIGNAL(EmitDecodetTextFt(QStringList)), this, SLOT(SetDecodetTextFtQ65(QStringList)));
    connect(DecFt8_2, SIGNAL(EmitBackColor()), this, SLOT(ThrSetBackColor()));
    DecFt8_3 = new DecoderFt8(3);
    connect(DecFt8_3, SIGNAL(EmitDecodetTextFt(QStringList)), this, SLOT(SetDecodetTextFtQ65(QStringList)));
    connect(DecFt8_3, SIGNAL(EmitBackColor()), this, SLOT(ThrSetBackColor()));
    DecFt8_4 = new DecoderFt8(4);
    connect(DecFt8_4, SIGNAL(EmitDecodetTextFt(QStringList)), this, SLOT(SetDecodetTextFtQ65(QStringList)));
    connect(DecFt8_4, SIGNAL(EmitBackColor()), this, SLOT(ThrSetBackColor()));
    DecFt8_5 = new DecoderFt8(5);
    connect(DecFt8_5, SIGNAL(EmitDecodetTextFt(QStringList)), this, SLOT(SetDecodetTextFtQ65(QStringList)));
    connect(DecFt8_5, SIGNAL(EmitBackColor()), this, SLOT(ThrSetBackColor()));
    }
    if ((all || (ident >= 14 && ident <= 17)) && !DecQ65)
    {
        QString const p = nbm_q65_path_;
    DecQ65 = new DecoderQ65(p);
    nbm_made << QString("Q65 (%1 MB)").arg(sizeof(DecoderQ65)/1048576.0,0,'f',1);   // IC8TEM-Claude (4/12, T1 misura)
    connect(DecQ65, SIGNAL(EmitDecodetText(QStringList)), this, SLOT(SetDecodetTextFtQ65(QStringList)));
    connect(DecQ65, SIGNAL(EmitBackColor()), this, SLOT(SetBackColorQ65()));
    connect(DecQ65, SIGNAL(EmitAvgSavesQ65(int,int)), this, SIGNAL(EmitAvgSavesQ65(int,int)));
    connect(DecQ65, SIGNAL(EmitPileupList(QStringList)), this, SIGNAL(EmitQ65PileupList(QStringList)));//IC8TEM v34
    connect(DecQ65, SIGNAL(EmitQ65CopiedDx(QString)), this, SIGNAL(EmitQ65CopiedDx(QString)));//IC8TEM v34
    }
    // IC8TEM-Claude T1 (4/12): SuperFox (~14,6 MB) solo se SetMsh ha acceso id_mshf (mai in NBMODES).
    if ((all || (extra && ident == 11 && id_mshf)) && !DecSFox)
    {
	DecSFox = new DecoderSFox();
    nbm_made << QString("SuperFox (%1 MB)").arg(sizeof(DecoderSFox)/1048576.0,0,'f',1);   // IC8TEM-Claude (4/12, T1 misura)
    connect(DecSFox, SIGNAL(EmitDecodetText(QStringList)), this, SLOT(SetDecodetTextFtQ65(QStringList)));
    connect(DecSFox, SIGNAL(EmitBackColor()), this, SLOT(SetBackColorQ65()));
    if (!all) DecSFox->SetTxFreq(s_nftx);   // IC8TEM-Claude T1 (4/12): creato tardi, riceve l'ultima frequenza TX
    }
    // IC8TEM-Claude (4/12, T1 misura): una riga solo quando si crea davvero qualcosa (dimensione fissa degli oggetti)
    if (nbm_log && !nbm_made.isEmpty())
        nbm_log(QString("T1 MSHV: creati sotto-decoder per modo %1%2: %3").arg(ident).arg(extra ? " (thread extra)" : "").arg(nbm_made.join(", ")));
}

// IC8TEM-Claude (22/12, voce 551, revisione avversaria): modo chiesto durante una decodifica, messo a thread fermo
void DecoderMs::nbmApplyNextMode()
{
    if (nbm_next_mode_ >= 0 && !thred_busy) setMode(nbm_next_mode_);
}
void DecoderMs::setMode(int ident)
{
    // IC8TEM-Claude (22/12, voce 551, revisione avversaria): un clic su un altro modo mentre il thread decodifica
    // cambiava s_mode e DEC_SAMPLE_RATE sotto i suoi piedi (il pezzo dopo lavorava con le misure dell'altro modo e
    // scriveva oltre gli array sulla pila: sul Mac una chiusura inattesa) e distruggeva i piani FFT in uso. Ora la
    // decodifica in corso finisce col suo modo; quello nuovo lo mette nbmApplyNextMode prima del periodo dopo
    if (thred_busy)
    {
        nbm_next_mode_ = ident;
        return;
    }
    nbm_next_mode_ = -1;
    nbmEnsureSubDecoders (ident);   // NBMODES-IC8TEM (T1)
    // IC8TEM-Claude T1 (4/12): tabelle MSK144 e array JT65 solo per i modi che li leggono, prima di cambiare s_mode
    if (ident == 0 || ident == 12) nbmEnsureMskTables();
    if (ident == 7 || ident == 8 || ident == 9) nbmEnsureJt65Arrays();
    bool const nbm_msk_new = (ident == 0 || ident == 12) && !nbm_msk_s_corrs_ok_;
    static int prev_mod = 2;
    s_mode = ident;
    if (s_mode == 14 || s_mode == 15 || s_mode == 16 || s_mode == 17) allq65 = true;
    else allq65 = false;
    
    if (s_mode>0 && s_mode<7) DEC_SAMPLE_RATE = DEC_SAMPLE_RATE_11025;//2.65  
    else DEC_SAMPLE_RATE = DEC_SAMPLE_RATE_12000;

    // IC8TEM-Claude T1 (4/12): s_corrs si riempie qui, dopo DEC_SAMPLE_RATE (12000 in MSK144/MSKMS); il vecchio
    // costruttore lo faceva prima che DEC_SAMPLE_RATE avesse un valore. s_corrs si legge solo con SetMsk144RxEqual
    // (mai chiamata in NBMODES), quindi le decodifiche non cambiano. Le tabelle restano fino al distruttore e la
    // frequenza MSK e' sempre 12000, percio' al ritorno in MSK144 i valori sono gia' quelli giusti.
    if (nbm_msk_new && s_corrs)
    {
        analytic_msk144_2_init_s_corrs_full();
        nbm_msk_s_corrs_ok_ = true;
    }

    is_new_rpt_msk = false;//reset s_list_rpt_msk QStringList
    f2a.DestroyPlansAll(true);//2.09  true inidiatly

    if (prev_mod == 14 || prev_mod == 15 || prev_mod == 16 || prev_mod == 17) { if (DecQ65) DecQ65->SetClearAvgQ65all(); }
    prev_mod = ident;
    { if (DecFt8_0) DecFt8_0->SetModeChangedStaticAll(); }
}
void DecoderMs::analytic(double *d,int d_count_begin,int npts,int nfft,double *s,double complex *c)
{
    int nh=nfft/2;
    double fac=(double)2.0/nfft;
    //qDebug()<<d[2]<<d[3];

    for (int i = 0; i<npts; i++)
        c[i]=fac*d[i+d_count_begin];

    //for (int j = npts+1; j<nfft; j++)
    for (int j = npts; j<nfft; j++)
        c[j]=0.0;

    f2a.four2a_c2c(c,nfft,-1,1);               //!Forward c2c FFT

    for (int x = 0; x<nh; x++)
        //s[x]=real(c[x])**2 + aimag(c[x])**2
        s[x]=pomAll.ps_hv(c[x]);

    c[0]=0.5*c[0];
    //qDebug()<<nh;
    //for (int y = nh+2; y<nfft; y++)
    for (int y = nh+1; y<nfft; y++)
        c[y]=0.0+0.0*I;

    f2a.four2a_c2c(c,nfft,1,1);                //!Inverse c2c FFT

    //c[1] = 4.9+6*I;
    //c[2] = 6.7+6*I;
    //s[1]= 56.7;
    //qDebug()<<d[100]<<creal(c[100])<<cimag(c[100]);//<<creal(cdat[1])<<creal(cdat[2]);
}
void DecoderMs::move_da_to_da(double*x,int begin_x, double*y,int begin_y,int y_end)
{
    for (int i = 0; i<y_end; i++) y[i+begin_y]=x[i+begin_x];
}
void DecoderMs::smooth(double *x,int nz)
{
    double x0=x[0];
    for (int i = 1; i<nz-1; i++)
    {
        double x1=x[i];
        x[i]=0.5*x[i] + 0.25*(x0+x[i+1]);
        x0=x1;
    }
    return;
}
int DecoderMs::ping(double *s,int nz,double dtbuf,int slim,double wmin,double pingdat_[100][3])
{
    int nping=0;
    double peak=0.0;
    bool inside = false;
    //!###    sdown=slim-1.0
    double snrlim=(double)pow(10.0,(0.1*(double)slim)) - 1.0;
    double sdown=10.0*log10(0.25*snrlim + 1.0);
    //qDebug()<<snrlim<<sdown;

    int i0=0; //!Shut up compiler warnings. -db
    double tstart=0.0; //!Shut up compiler warnings. -db
    //c++   ==.EQ. !=.NE. >.GT. <.LT. >=.GE. <=.LE.
    //qDebug()<<slim<<sdown<<wmin;
    //int two = 0;
    for (int i = 1; i<nz; i++)
    {  //do i=2,nz

        if (s[i]>=(double)slim && !inside)
        {
            //i0=i
            //if(two>1)
            //{
            i0=i;//HV
            tstart=(double)i0*dtbuf;
            inside=true;
            peak=0.0;
            //qDebug()<<"ping============================"<<tstart;
            //two = 0;
            //}
            //two++;
        }
        //else
        //two=0;
        if (inside && s[i]>peak)
            peak=s[i];

        //qDebug()<<nz<<i<<inside;
        if (inside && (s[i]<sdown || i==nz-1))//vartia do nz-1
        {
            if (i>i0)
            {
                //qDebug()<<dtbuf<<dtbuf*(double)(i-i0);
                if (dtbuf*(double)(i-i0)>=wmin)
                {
                    pingdat_[nping][0]=tstart;
                    pingdat_[nping][1]=dtbuf*(double)(i-i0);//+0.02
                    pingdat_[nping][2]=peak;
                    //qDebug()<<pingdat_[nping][0]<<pingdat_[nping][1]<<pingdat_[nping][2];

                    if (nping<99)// garmi <=99 e 100 a pingdat[3][100] max 99
                        nping++;
                }
                inside=false;
                peak=0.0;
            }
        }
    }
    return nping;
}
void DecoderMs::xfft(double complex *c,double *d,int nfft)
{
    //! Real-to-complex FFT.
    //four2a((double complex*)x,nfft,1,-1,0);
    f2a.four2a_d2c(c,d,nfft,-1,0);
}
void DecoderMs::zero_int_beg_end(int*d,int begin,int end)
{
    for (int i = begin; i<end; i++)
    {
        //d[i]=0.0;
        d[i]=0;
        //qDebug()<<i;
    }
}
void DecoderMs::ssort(double *x,double *y,int n,int kflag)
{
    double r, t, tt, tty, ty;
    int i, ij, j, k, kk, l, m, nn;
    int il[21];
    int iu[21];
    //c++   ==.EQ. !=.NE. >.GT. <.LT. >=.GE. <=.LE.
    nn = n;
    if (nn < 1)
    {
        //print*,'ssort: The number of sort elements is not positive.'
        //print*,'ssort: n = ',nn,'   kflag = ',kflag
        return;
    }

    kk = abs(kflag);//fabs ????
    if (kk!=1 && kk!=2)
    {
        //print *,'The sort control parameter, k, is not 2, 1, -1, or -2.'
        return;
    }

	//! Alter array x to get decreasing order if needed
    if (kflag <= -1)
    {
        for (i = 0; i<nn; i++)//2.12
            x[i] = -x[i];
    }

    if (kk >= 2) goto c100;

	//! Sort x only
    m = 1;
    i = 0;
    j = nn;
    r = 0.375e0;

c20:
    if (i == j) goto c60;
    if (r <= 0.5898437e0)
        r = r+3.90625e-2;
    else
        r = r-0.21875e0;

c30:
    k = i;

	//! Select a central element of the array and save it in location t
    ij = i + int((j-i)*r);
    t = x[ij];

	//! If first element of array is greater than t, interchange with t
	//c++   ==.EQ. !=.NE. >.GT. <.LT. >=.GE. <=.LE.
    if (x[i] > t)
    {
        x[ij] = x[i];
        x[i] = t;
        t = x[ij];
    }
    l = j;

	//! If last element of array is less than than t, interchange with t
    if (x[j] < t)
    {
        x[ij] = x[j];
        x[j] = t;
        t = x[ij];

	//! If first element of array is greater than t, interchange with t
        if (x[i] > t)
        {
            x[ij] = x[i];
            x[i] = t;
            t = x[ij];
        }
    }

	//! Find an element in the second half of the array which is smaller than t
c40:
    l = l-1;
    if (x[l] > t) goto c40;

	//! Find an element in the first half of the array which is greater than t
c50:
    k = k+1;
    if (x[k] < t) goto c50;

	//! Interchange these elements
	//c++   ==.EQ. !=.NE. >.GT. <.LT. >=.GE. <=.LE.
    if (k <= l)
    {
        tt = x[l];
        x[l] = x[k];
        x[k] = tt;
        goto c40;
    }

	//! Save upper and lower subscripts of the array yet to be sorted
    if (l-i > j-k)
    {
        il[m] = i;
        iu[m] = l;
        i = k;
        m = m+1;
    }
    else
    {
        il[m] = k;
        iu[m] = j;
        j = l;
        m = m+1;
    }
    goto c70;

	//! Begin again on another portion of the unsorted array
c60:
    m = m-1;
    if (m == 0) goto c190;
    i = il[m];
    j = iu[m];

c70:
    if (j-i >= 1) goto c30;
    if (i == 1) goto c20;
    i = i-1;

c80:
    i = i+1;
    if (i == j) goto c60;
    t = x[i+1];
    if (x[i] <= t) goto c80;
    k = i;

c90:
    x[k+1] = x[k];
    k = k-1;
    if (t < x[k]) goto c90;
    x[k+1] = t;
    goto c80;

	//! Sort x and carry y along
c100:
    m = 1;
    i = 0;
    j = nn;
    r = 0.375e0;

c110:
    if (i == j) goto c150;
    if (r <= 0.5898437e0)
        r = r+3.90625e-2;
    else
        r = r-0.21875e0;

c120:
    k = i;
	//c++   ==.EQ. !=.NE. >.GT. <.LT. >=.GE. <=.LE.
	//! Select a central element of the array and save it in location t
    ij = i + int((j-i)*r);
    t = x[ij];
    ty = y[ij];
	//qDebug()<<"kkk"<<ij;
	//! If first element of array is greater than t, interchange with t
    if (x[i] > t)
    {
        x[ij] = x[i];
        x[i] = t;
        t = x[ij];
        y[ij] = y[i];
        y[i] = ty;
        ty = y[ij];
    }
    l = j;
	//! If last element of array is less than t, interchange with t
    if (x[j] < t)
    {
        x[ij] = x[j];
        x[j] = t;
        t = x[ij];
        y[ij] = y[j];
        y[j] = ty;
        ty = y[ij];
	//! If first element of array is greater than t, interchange with t

        if (x[i] > t)
        {
            x[ij] = x[i];
            x[i] = t;
            t = x[ij];
            y[ij] = y[i];
            y[i] = ty;
            ty = y[ij];
        }
    }
	//! Find an element in the second half of the array which is smaller than t
c130:
    l = l-1;
    if (x[l] > t) goto c130;
	//c++   ==.EQ. !=.NE. >.GT. <.LT. >=.GE. <=.LE.
	//! Find an element in the first half of the array which is greater than t

c140:
    k = k+1;
    if (x[k] < t) goto c140;

	//! Interchange these elements

    if (k <= l)
    {
        tt = x[l];
        x[l] = x[k];
        x[k] = tt;
        tty = y[l];
        y[l] = y[k];
        y[k] = tty;
        goto c130;
    }

	//! Save upper and lower subscripts of the array yet to be sorted

    if (l-i > j-k)
    {
        il[m] = i;
        iu[m] = l;
        i = k;
        m = m+1;
    }
    else
    {
        il[m] = k;
        iu[m] = j;
        j = l;
        m = m+1;
    }
    goto c160;

	//! Begin again on another portion of the unsorted array
	//c++   ==.EQ. !=.NE. >.GT. <.LT. >=.GE. <=.LE.
c150:
    m = m-1;
    if (m == 0) goto c190;
    i = il[m];
    j = iu[m];

c160:
    if (j-i >= 1) goto c120;
    if (i == 1) goto c110;
    i = i-1;

c170:
    i = i+1;
    if (i == j) goto c150;
    t = x[i+1];
    ty = y[i+1];
    if (x[i] <= t) goto c170;
    k = i;

c180:
    x[k+1] = x[k];
    y[k+1] = y[k];
    k = k-1;
    if (t < x[k]) goto c180;
    x[k+1] = t;
    y[k+1] = ty;
    goto c170;

	//! Clean up
c190:
    if (kflag <= -1)
    {
        for (i = 0; i<nn; i++)
            x[i] = -x[i];
    }
}
void DecoderMs::sort(int n,double *arr)
{
    double *tmp = new double[n];
    ssort(arr,tmp,n,1);
    delete [] tmp;
}
double DecoderMs::pctile(double *x,int begin_x,double *tmp,int nmax,double npct)
{
    for (int i = 0; i<nmax; i++)
    {//do i=1,nmax
        tmp[i]=x[i + begin_x];
    }

    sort(nmax,tmp);// garmi???
    //for (int i = 0; i<nmax; i++)
    //qDebug()<<i<<tmp[i];

    int j=(int)((double)nmax*0.01*npct);
    //if (j<1)
    //	j=1;
    if (j<0)
        j=0;
    if (j>nmax-1) j=nmax-1; //v1.35 if(j.gt.npts) j=npts
    //qDebug()<<"SSSSSSSSSSSSSSS"<<j<<tmp[j];
    return tmp[j];
}
void DecoderMs::tweak1(double complex *ca,int jz,double f0,double complex *cb)
{
    //double twopi = 0.0;
    double complex w,wstep;
    //double complex w4;
    //qDebug()<<"DEC_SAMPLE_RATE="<<DEC_SAMPLE_RATE;
    //if (twopi==0.0) twopi=8.0*atan(1.0);
    w=1.0+1.0*I;
    double dphi=twopi*f0/DEC_SAMPLE_RATE;//11025.0;//DEC_SAMPLE_RATE;
    //wstep=cmplx(cos(dphi),sin(dphi));
    wstep=cos(dphi)+sin(dphi)*I;
    //w=w*wstep;

    for (int i = 0; i<jz; i++)
    {
        w=w*wstep;
        //w4=w;
        cb[i]=w*ca[i];
    }
}
void DecoderMs::indexx(int n,double *arr,int *indx)
{
    const int NMAX=3000;
    double brr[NMAX];
    double indx1[NMAX];
    //c++   ==.EQ. !=.NE. >.GT. <.LT. >=.GE. <=.LE.
    if (n>NMAX)
    {
        //print*,'n=',n,' too big in indexx.'
        return;
    }
    for (int i = 0; i<n; i++)
    {
        brr[i]=arr[i];
        indx1[i]=i;
    }
    //qDebug()<<n;
    ssort(brr,indx1,n,2);

    for (int i = 0; i<n; i++)
    {
        indx[i] = (int)indx1[i];
        //qDebug()<<indx[i];
    }
}
void DecoderMs::SetNexColor(bool f)
{
    f_back_color = f;
}
void DecoderMs::SetBackColor()
{
    if (f_back_color) f_back_color = false;
    else f_back_color = true;
    emit EmitBackColor(f_back_color);
}
void DecoderMs::wsjt1_mtdecode(double*raw_in,int count_in,bool pick)
{
    int disp_lines_dec_cou = 0;
    bool f_only_one_color = true;
    int nstep = 221;//20ms hv 221
    int istep = 221;//20ms hv
    int nz=count_in/nstep;
    double sigdb[3100];
    double base1;
    double work[3100];
    int nping = 0;

    int MinWidth=40;  //1.34 40 !Minimum width of pings, ms 40
    // IC8TEM-Claude (10/12, voce 110): in FSK441/FSK315 la larghezza minima si regola (testo parziale dei ping corti)
    if (s_mode == 2 || s_mode == 3) MinWidth = nbm_fsk_min_width_ms < 20 ? 20 : nbm_fsk_min_width_ms;
    int slim = G_MinSigdB;     //it t74=0db t75=-20bd MinWidth !Minimum ping strength, dB

    if (slim<-2)//1.77 -2 no possible -3,-4...
        slim = -2;

    int DFTol = G_DfTolerance; //+-200hz da go tarsi i v fsk441 i jtms???
    int nf1=-G_DfTolerance;
    int nf2=G_DfTolerance;
    double wmin=0.001*(double)MinWidth*(19.95/20.0);//qDebug()<<wmin;
    //double wmin=0.001*(double)slim*(19.95/20.0);
    //qDebug()<<wmin;//=0,0399
    double pingdat_[100][3];
    double dt=1.0/DEC_SAMPLE_RATE;

    double ps[128]={0.0};
    //double *ps = new double[128];


    double mswidth = 0.0;//width ms in table
    int nrpt;// report
    double peak;// db report

    //itol=5                                       #Default tol=400 Hz
    //      0  1  2  3   4   5   6
    //ntol=(10,25,50,100,200,400,600)              #List of available tolerances

    //bool pick = true;// no pink
    int indx[3100];

    int msglen = 0;//??
    double bauderr = 0.0;
    noffset_fsk441_dfx =0;
    //f0 = 0.0;
    // IC8TEM-Claude (10/12, voce 150): ping FSK441 del periodo per la somma (solo decodifica del periodo, non il clic)
    bool const nbmAccum = nbm_fsk_accum && !pick && s_mode == 2;
    std::vector<std::string> nbmShown;   // righe dei ping singoli del periodo
    nbm_fsk_frags_.clear ();

    //! Find signal power at suitable intervals to search for pings.
    double dtbuf=(double)istep/DEC_SAMPLE_RATE;
    ///qDebug()<<dtbuf<<dt;
    for (int n = 0; n<nz; n++)
    {
        double s=0.0;
        int ib=(n+1)*istep;
        int ia=ib-istep+0;
        for (int i = ia; i<ib; i++)
        {
            //qDebug()<< i<<ia<<ib;
            s+=raw_in[i]*raw_in[i];
        }

        sigdb[n]=((double)s/(double)istep);
        //sigdb[n]*=0.01;
        //qDebug()<<n;//<<ib<<count_in;
    }
    ///////////////////////////////////////////////////////////////
    if (!pick)// tuk ima da se raboti HV
    {
        //! Remove initial transient from sigdb
        indexx(nz,sigdb,indx);
        //indexx_msk(sigdb,nz,indx);

        int imax=0;
        for (int i = 0; i<50; i++)
        {
            if (indx[i]>50) goto c10;
            imax=fmax(imax,indx[i]);
        }
c10:
        for (int i = 0; i<50; i++)
        {
            //if(indx(nz+1-i).gt.50) go to 20
            //imax=max(imax,indx(nz+1-i))
            if (indx[nz-1-i]>50) goto c20;
            imax=fmax(imax,indx[nz-1-i]);
        }
c20:
        imax+=6;            //!Safety margin  imax=imax+6            !Safety margin
        base1=sigdb[indx[nz/2]]; //qDebug()<< sigdb[indx[0]]*10.0 << sigdb[indx[nz/2]]*10.0<<sigdb[indx[nz-1]]*10.0;
        for (int i = 0; i<imax; i++)
            sigdb[i]=base1;
        //qDebug()<< imax << base1;
        //base1 *= 5.0;
    }
    //////////////////////////////////////////////////////////////
    smooth(sigdb,nz);
    base1 = pctile(sigdb,0,work,nz,50);

    if (!pick && base1<10000.0)//1.77
        base1 *= 1.6;//1.77 1.3to1.7 ok
    //qDebug()<<"TTTTTTTTTTTTTTTT"<< base1;

    if (base1==0.0)// no devide by zero
        base1=1.0;
    //QString sss = "";
    for (int i = 0; i<nz; i++)
    {
        sigdb[i]=pomAll.db(sigdb[i]/base1) - 1.0;//-1.0
        //sss.append(QString("%1").arg(sigdb[i],0,'f',1));
        //sss.append(",");
    }
    //qDebug()<<"222 mi="<<sss;
    nping = ping(sigdb,nz,dtbuf,slim,wmin,pingdat_);
    if (!pick && (s_mode == 2 || s_mode == 3)) nbm_fsk_stats[0] += nping;   // voce 110: banco
    //qDebug()<<nping;
    //nping = 1;
    //! If this is a "mouse pick" and no ping was found, force a pseudo-ping
    //! at center of data.
    //c++   ==.EQ. !=.NE. >.GT. <.LT. >=.GE. <=.LE.
    //nping=0;
    if (pick && nping==0)// predizvikva pone edno 4etene ako e pod shuma slim i nping==0
    {
        pingdat_[nping][0]=(0.5*(double)count_in)*dt - 0.08;//1.34 = -0.1->dae w sredata  0.08   problem triabva da se oprawi
        //pingdat_[nping][0]=((double)count_in/2.0)*dt;// problem triabva da se oprawi

        if (s_mode==3)//fsk315
            pingdat_[nping][1]=0.34; //hv v1.04 0.16 to 0.34 tested fsk315
        else
            //fsk441 and jtms
            pingdat_[nping][1]=0.22; //hv v1.01 0.16 to 0.22 tested fsk441 and jtms

        pingdat_[nping][2]=1.0;
        if (nping<99)// max 99 v c++
            nping++;
    }
    //int iping = 0;
    //for (int i = 0; i<nping; i++)
    //qDebug()<<pingdat[0][i]<<pingdat[1][i]<<pingdat[2][i];
    //qDebug()<<nping;

    int nbmClicks = 0;   // IC8TEM-Claude (11/12, voce 210): impulsi scartati in questa passata (registro: i primi 5 e il totale)
    for (int iping = 0; iping<nping; iping++)
    {
        //! Find starting place and length of data to be analyzed:
        QStringList list;
        QString msg;
        bool nbmPartial = false;   // IC8TEM-Claude (10/12, voce 110): ping corto accettato con le soglie del clic
        int dfx_all = 0;
        double f0 = 0.0;
        double tstart=pingdat_[iping][0];
        double width=pingdat_[iping][1]; //+0.05
        //qDebug()<<"WidthP="<<tstart<<width;
        peak=pingdat_[iping][2];
        mswidth=10*(int)(100.0*width);

        //jj=(tstart-0.02)/dt ->hv 0.98
        int jj=(int)((double)(tstart-0.02)/dt);//0.02 here and void-chk441() start -20ms
        //qDebug()<<"jj="<<jj;
        //if(jj.lt.1) jj=1
        if (jj<0) jj=0;

        //jjz=nint((width+0.02)/dt)+1 // +0.02 -> hv ne decodira short pings v0.98
        int jjz;
        if (s_mode==3)//fsk315
            jjz=(int)(((double)(width+0.18)/dt)+1.0); //fsk315 v1.04 +0.36 or 0.18 tested  //
        else
            //fsk441 and jtms
            jjz=(int)(((double)(width+0.05)/dt)+1.0);//0.05 fsk441 here and void-chk441() HV v0.98 +0.06 from +0.02 for short pings 0.05->v1.43

        //jjz=min(jjz,jz+1-jj)
        //qDebug()<<jjz;
        //count_in = 330760;
        jjz=fmin(jjz,count_in+1-jj);
        //qDebug()<<"beg="<<jj<<"end"<<jjz<<"jj+jjz="<<jj+jjz<<"all="<<count_in;

        //c++   ==.EQ. !=.NE. >.GT. <.LT. >=.GE. <=.LE.
        //! Assemble a signal report:
        double nwidth=0.0;
        /*if (width>=0.04) nwidth=1;  //k1jt !These might depend on NSPD
        if (width>=0.12) nwidth=2;
        if (width>1.00) nwidth=3;*/

        if (width>=0.0) nwidth=2;     //lz2hv duration Hanbook 7.00
        if (width>=0.5) nwidth=3;
        if (width>=1.0) nwidth=4;
        if (width>=5.0) nwidth=5;

        int nstrength=6;
        /*if (peak>=11.0) nstrength=7; //k1jt
        if (peak>=17.0) nstrength=8;
        if (peak>=23.0) nstrength=9;*/

        if (peak>=5.0) nstrength=7;    //lz2hv S-unit Hanbook 7.00
        if (peak>=11.0) nstrength=8;   //be6e 10
        if (peak>=15.0) nstrength=9;

        nrpt=10*nwidth + nstrength;
        //int istart = s_time_sec;
        double t2=tstart + dt*(s_in_istart);//-1 ne pri men start at 0


        //qDebug()<<"T2="<<t2<<iping;
        //int jj = 0;
        //int jjz = count_in;
        if (s_mode == 2 || s_mode == 3)//fsk441 fsk315
        {   //qDebug()<<"Count="<<count_in<<"Start="<<jj<<"Width="<<jjz;
            //! Compute average spectrum of this ping.

            // IC8TEM-Claude (11/12, voce 210, IC8TEM: «idea interessante, manda a compilare»): impulso a larga banda
            // (termostato del vicino, guida RTL-SDR di M1GEO): corto (<= 25 ms sopra -10 dB dal picco), piatto su tutta
            // la banda e senza i 4 toni FSK441 -> niente spec441/longx, che ne farebbero testo spazzatura. Solo FSK441 e
            // solo dal decoder periodico: il clic dell'operatore decodifica sempre
            if (s_mode == 2 && !pick && nbm_fsk_impulse_reject)
            {
                nbm::impulse::Verdict const iv = nbm::impulse::judge(raw_in, count_in, jj, jj + jjz);
                if (iv.impulse)
                {
                    nbm_fsk_impulses++;
                    if (nbm_log && ++nbmClicks <= 5)
                        nbm_log(QString("IMPULSO SCARTATO %1 %2 s, %3 ms, %4 dB (piattezza %5, toni %6, simboli FSK441 %7)")
                                .arg(s_time).arg(t2, 0, 'f', 2).arg(iv.ms, 0, 'f', 0).arg((int)peak)
                                .arg(iv.flatness, 0, 'f', 2).arg(iv.toneRatio, 0, 'f', 1).arg(iv.toneFit, 0, 'f', 2));
                    continue;
                }
            }
            f0 = spec441(raw_in,jj,jjz,ps);
            //longx(dat(jj),jjz,ps,DFTolerance,noffset,msg,msglen,bauderr)???? dat(jj)
            //qDebug()<<"WidthP="<<jj<<jjz<<f0;
            /*QString sss = "";///gen_osd174_[174][87];
            for (int z= 0; z < 128; z++)//decoded=87   cw-174 
            {
                sss.append(QString("%1").arg((int)ps[z]));
                sss.append(",");
            }
            qDebug()<<"222 mi="<<sss;*/
            msg = longx(raw_in,jj,jjz,ps,DFTol,msglen,bauderr,s_mode);
            //msg->setfont
            dfx_all = (int)noffset_fsk441_dfx;
            //dfx_all = 401;
            //s_time_sec =t2;

            int nfreeze = 0;
            int mousedf = 0;
            int nok = 0;
            double dfx_real_hv = 0.0;

            //double width1 = 0.120;
            nok = chk441(raw_in,count_in,tstart,width,nfreeze,mousedf,DFTol,pick,s_mode,dfx_real_hv);
            // IC8TEM-Claude (10/12, voce 150): ogni ping FSK441 con qualche carattere e un po' di forza entra nella somma
            // del periodo, anche se da solo non da' una riga (e' proprio il caso che la somma recupera). DF da chk441
            // (passo 2,7 Hz), peso = CCF di chk441. Al massimo 24 ping per periodo (i piu' forti): CPU dei PC vecchi
            if (nbmAccum && msglen >= 3 && nbm_chk_ccf_ >= nbm_fsk_accum_ccf_min && dfx_real_hv >= nf1 && dfx_real_hv <= nf2
                && nbm_fsk_probs_.size () >= 3)
            {
                nbm::fsk441acc::Fragment fr;
                fr.probs = nbm_fsk_probs_;
                fr.weight = nbm_chk_ccf_;
                fr.df = dfx_real_hv;
                fr.t = t2;
                fr.ms = (int)mswidth;
                fr.db = (int)peak;
                fr.f0 = f0;
                nbm_fsk_frags_.push_back (std::move (fr));
                nbm_fsk_accum_stats[0]++;
                if (nbm_fsk_frags_.size () > 24)
                {
                    auto w = std::min_element (nbm_fsk_frags_.begin (), nbm_fsk_frags_.end (),
                        [] (nbm::fsk441acc::Fragment const& a, nbm::fsk441acc::Fragment const& b) {return a.weight < b.weight;});
                    nbm_fsk_frags_.erase (w);
                }
            }
            //qDebug()<<nok;
            //qDebug()<<"nping="<<nping<<iping<<"msglen="<<msglen<<"nok="<<nok<<tstart<<width;
            if (msglen==0)//!Reject non-FSK441 signals
            {
                if (!pick) nbm_fsk_stats[1]++;
                goto c100;
            }
            if (nok==0)
            {
                // IC8TEM-Claude (10/12, voce 110, IC8TEM: «anche il testo parziale»): un ping corto porta pochi caratteri e
                // chk441 lo scarta spesso. Con i parziali accesi, fino a nbm_fsk_partial_max_s si usano le soglie che MSHV
                // usa gia' per il clic sul display (CCF 2,1 invece di 3,0, aggancio 0,60 invece di 0,75): la riga si mostra
                if (nbm_fsk_partial && !pick && width <= nbm_fsk_partial_max_s && nbm_chk_ccf_ >= 2.1 && nbm_chk_sb_ >= 0.60)
                    nbmPartial = true;
                else
                {
                    if (!pick) nbm_fsk_stats[2]++;
                    goto c100;
                }
            }

            //c++   ==.EQ. !=.NE. >.GT. <.LT. >=.GE. <=.LE.
            //if(.not.pick .and. ((noffset.lt.nf1 .or. noffset.gt.nf2))) goto 100
            //qDebug()<<dfx_all<<nf1<<dfx_all<<nf2;
            if (!pick && ((dfx_all<nf1 || dfx_all>nf2)))
            {
                nbm_fsk_stats[3]++;
                goto c100;
            }

            dfx_all = (int)dfx_real_hv;//HV v1.09
        }


        if (s_mode == 1)//jtms
        {
            int jjzz=fmin(jjz,2*DEC_SAMPLE_RATE); // !Max data size 2 s
            //qDebug()<<"dat_c_beginJTMS="<<jj<<jjz;
            jtms(raw_in,jj,jjzz,DFTol,t2,mswidth,int(peak),nrpt,pick,f_only_one_color,disp_lines_dec_cou);
            goto c100;
        }

        if (f_only_one_color)
        {
            f_only_one_color = false;
            SetBackColor();
        }
        list <<s_time<<QString("%1").arg(t2,0,'f',1)<<QString("%1").arg(mswidth)<<
        QString("%1").arg((int)peak)<<QString("%1").arg(nrpt)<<QString("%1").arg(dfx_all)
        <<msg<<QString("%1").arg((int)f0);
        // IC8TEM-Claude (10/12, voce 110): colonna 8 = "p" se la riga viene da un ping corto accettato come parziale
        if (s_mode == 2 || s_mode == 3)
        {
            list << (nbmPartial ? QStringLiteral ("p") : QString {});
            if (!pick) {nbm_fsk_stats[4]++; if (nbmPartial) nbm_fsk_stats[5]++;}
        }
        emit EmitDecodetText(list,s_fopen,true);//1.27 psk rep   fopen bool true    false no file open
        if (nbmAccum) nbmShown.push_back (msg.toStdString ());   // voce 150

        if (s_mousebutton == 0 && disp_lines_dec_cou < MAX_DISP_DEC_COU) //mousebutton Left=1, Right=3 fullfile=0 rtd=2
        {
            disp_lines_dec_cou++;
            emit EmitDecLinesPosToDisplay(disp_lines_dec_cou,t2,t2,s_time);
        }

c100:
        continue;
    }

    // IC8TEM-Claude (10/12, voce 150, IC8TEM: «ok apri una nuova sessione e compila»): somma dei ping deboli dello
    // stesso periodo alla stessa frequenza e vincolo del QSO (FSK441-PLUS di GW4WND, widgets/NbmFsk441Accum.hpp).
    // Le righe sommate arrivano dopo quelle dei ping singoli, colonna 8 = "a": non cambiano niente di gia' mostrato
    if (nbmAccum && nbm_fsk_frags_.size () >= 2)
    {
        QElapsedTimer nbmTimer;
        nbmTimer.start ();
        auto const res = nbm::fsk441acc::accumulate (nbm_fsk_frags_, nbm_fsk_qso_, nbmShown);
        int const us = (int)(nbmTimer.nsecsElapsed () / 1000);
        nbm_fsk_accum_stats[1]++;
        nbm_fsk_accum_stats[3] = us;
        for (auto const& r : res)
        {
            if (f_only_one_color)
            {
                f_only_one_color = false;
                SetBackColor();
            }
            double const pk = r.db;
            int nrptA = 10*(r.ms >= 1000 ? 4 : r.ms >= 500 ? 3 : 2) + (pk >= 15.0 ? 9 : pk >= 11.0 ? 8 : pk >= 5.0 ? 7 : 6);
            QStringList list;
            list <<s_time<<QString("%1").arg(r.t,0,'f',1)<<QString("%1").arg(r.ms)<<QString("%1").arg(r.db)
                 <<QString("%1").arg(nrptA)<<QString("%1").arg((int)std::lround (r.df))
                 <<QString::fromStdString (r.text)<<QString("%1").arg((int)r.f0)<<QStringLiteral ("a");   // revisione: f0 del gruppo
            nbm_fsk_accum_stats[2]++;
            emit EmitDecodetText(list,s_fopen,true);
        }
        if (nbm_log)
            nbm_log (QStringLiteral ("FSK441 somma dei ping: %1 ping raccolti, %2 righe sommate, %3 ms")
                     .arg (nbm_fsk_frags_.size ()).arg (res.size ()).arg (us / 1000.0, 0, 'f', 2));
    }
    // i ping restano fino al periodo dopo (al massimo 24, ~200 KB): il banco di prova li legge
    if (nbm_log && nbmClicks > 5)
        nbm_log(QString("IMPULSO SCARTATO %1: %2 impulsi in tutto nel periodo (scritti i primi 5)").arg(s_time).arg(nbmClicks));
}
void DecoderMs::set_double_to_d(double a,double*y,int n)
{
    for (int i = 0; i<n; i++) y[i]=a;
}
void DecoderMs::spec2d(double *data,int jz,double &sigma)
{
	//! Computes 2d spectrogram for FSK441 single-tone search and waterfall
	//! display.
    const int NFFT=256;
    const int NR=NFFT+2;
    const int NH=NFFT/2;
    int NQ=NFFT/4;
    double w1[7];
    double w2[7];
    double ps2[128];
    //complex c(0:NH)
    double x[NR];
    double complex c[NR];//2.09 ->[NH];
    double s[3100];
    int indx[3100];
    //double *s = new double[3100];
    //int *indx = new int[3100];
    //common/fcom/s(3100),indx(3100)
    //equivalence (x,c)
    //save
    double psavg0[128];
    double psavg[128];
    int nstep = 221;
    int nz=jz/nstep - 0;
    //int nchan=64;
    double s2_[3100][64];
    double df=(double)DEC_SAMPLE_RATE/(double)NFFT;
    //double base = 0.0;
    double afac;
    double smaxx;

    pomAll.zero_double_beg_end(psavg0,0,128);

    //! Compute the 2d spectrogram s2(nchan,nz).  Note that in s2 the frequency
    //! bins are shifted down 5 bins from their natural positions.
    int bins=5;

    set_double_to_d(0.0,psavg,NH);
    for (int n = 0; n<nz; n++)
    {//do n=1,nz
        //j=1 + (n-1)*nstep
        int j=(n)*nstep;//qDebug()<<j<<NFFT;
        //move(data(j),x,NFFT)
        move_da_to_da(data,j,x,0,NFFT);
        xfft(c,x,NFFT);

        double sum=0.0;
        for (int i = 0; i<NQ; i++)
        {//do i=1,NQ
            //s2[i][n]=real(c(5+i))**2 + aimag(c(5+i))**2
            s2_[n][i]=pomAll.ps_hv(c[bins+i]);
            sum=sum+s2_[n][i];
            //qDebug()<<i<<n;
        }
        s[n]=sum/(double)NQ;

        //! Accumulate average spectrum for the whole file.
        for (int i = 0; i<NH; i++)
            //do i=1,nh
            //psavg0(i) = psavg0(i)+ real(c(i))**2 + aimag(c(i))**2
            psavg0[i] = psavg0[i] + pomAll.ps_hv(c[i]);

    }

    //! Normalize and save a copy of psavg0 for plotting.  Roll off the
    //! spectrum at 300 and 3000 Hz.
    for (int i = 0; i<NH; i++)
    {//do i=1,nh
        psavg0[i]=3.e-5*psavg0[i]/(double)nz;// v 1.11
        double f=df*(double)(i+0);
        double fac=1.0;
        //c++   ==.EQ. !=.NE. >.GT. <.LT. >=.GE. <=.LE.
        if (f<300.0) fac=f/300.0;
        if (f>3000.0) fac=fmax(0.00333,(3300.0-f)/300.0);
        //psavg0(i)=(fac**2)*psavg0(i)
        psavg0[i]=(fac*fac)*psavg0[i];
    }

    //! Compute an average spectrum from the weakest 25% of time slices.
    //qDebug()<<nz;
    indexx(nz,s,indx);
    //indexx_msk(s,nz-1,indx);

    //for(int i = 0; i < nz; i++)
    //qDebug()<<"index="<<indx[i];

    //call zero(ps2,NQ)
    pomAll.zero_double_beg_end(ps2,0,NQ);// NQ e end
    for (int j = 0; j<nz/4; j++)
    {//do j=1,nz/4
        int k=indx[j];
        for (int i = 0; i<NQ; i++)
            //do i=1,NQ
            //ps2(i+5)=ps2(i+5)+s2(i,k)
            ps2[i+bins]=ps2[i+bins]+s2_[k][i];
    }
    //ps2(1)=ps2(5)
    //ps2(2)=ps2(5)
    //ps2(3)=ps2(5)
    //ps2(4)=ps2(5)
    ps2[0]=ps2[4];
    ps2[1]=ps2[4];
    ps2[2]=ps2[4];
    ps2[3]=ps2[4];

    double sum=0.0;
    for (int i = bins; i<59; i++)//
        //do i=6,59
        sum=sum+ps2[i];

    if (sum==0.0)
    {
        sigma=-999.0;
        goto c999;
    }

    //! Compute a smoothed spectrum without local peaks, and find its max.
    smaxx=0.0;
    for (int i = 3; i<NQ; i++)
    {//do i=4,NQ
        sum=0.0;
        for (int k = 0; k<7; k++)
        {//do k=1,7
            //w1(k)=ps2(i+k-4)
            w1[k]=ps2[i+k-3];
            sum=sum+w1[k];
        }
        double ave=sum/7.0;
        //c++   ==.EQ. !=.NE. >.GT. <.LT. >=.GE. <=.LE.
        //if(i.ge.14 .and. i.le.58) then
        if (i>=13 && i<=58)
        {
            //base = pctile(w1,0,w2,7-0,50);
            pctile(w1,0,w2,7,50);
            //ave=0.25*(w2(1)+w2(2)+w2(3)+w2(4))
            ave=0.25*(w2[0]+w2[1]+w2[2]+w2[3]);
        }
        //qDebug()<<ave;
        psavg[i]=ave;
        smaxx=fmax(psavg[i],smaxx);
    }

    //! Save scale factors for flattening spectra of pings.
    a1_=1.0;
    a2_=psavg[int(2*441/df)]/psavg[int(3*441/df)];//for fsk315 may be need change
    a3_=psavg[int(2*441/df)]/psavg[int(4*441/df)];//for fsk315 may be need change
    a4_=psavg[int(2*441/df)]/psavg[int(5*441/df)];//for fsk315 may be need change
    afac=4.0/(a1_+a2_+a3_+a4_);
    a1_=afac*a1_;
    a2_=afac*a2_;
    a3_=afac*a3_;
    a4_=afac*a4_;
    //a1_=0.413093;  //0.413093 0.73435 1.23157 1.62098
    //a2_=0.73435;
    //a3_=1.23157;
    //a4_=1.62098;
    //qDebug()<<"spec2d"<<a1_<<a2_<<a3_<<a4_;
    //! Normalize 2D spectrum by the average based on weakest 25% of time
    //! slices, smoothed, and with local peaks removed.
    for (int i = 0; i<NQ; i++)//nq=64
    {//do i=1,NQ
        for (int j = 0; j<nz; j++)
            //do j=1,nz
            //s2(i,j)=s2(i,j)/max(psavg(i+5),0.01*smaxx)
            s2_[j][i]=s2_[j][i]/fmax(psavg[i+bins],0.01*smaxx);
        //enddo
    }

    //! Find average of active spectral region, over the whole file.
    sum=0.0;
    for (int i = 8; i<52; i++)
    {//do i=9,52
        for (int j = 0; j<nz; j++)
            //do j=1,nz
            sum=sum+s2_[j][i];
        //enddo
    }
    sigma=sum/(double)(44*nz);

c999:
    return;
}
void DecoderMs::bzap(double*dat,int jz,int nadd,int mode,double*fzap)//,double*fzap
{
    //Find and remove birdies
    int NMAX=1024*1024;
    //int NMAXH=NMAX;

    double *x = new double[NMAX+10];
    double complex *c = new double complex[NMAX+10];
    //equivalence (x,c)

    double xn=log(double(jz))/log(2.0);
    int n=(int)xn;
    //c++   ==.EQ. !=.NE. >.GT. <.LT. >=.GE. <=.LE.
    if ((xn-n)>0.0)
        n++;

    int nfft=pow(2,n);

    if (nadd==0)// no devide by zero
        nadd=1;

    int nh=nfft/nadd;
    int nq=nh/2;
    for (int i = 0; i<jz; i++)
    {//do i=1,jz
        x[i]=dat[i];
    }
    if (nfft>jz)
        //zero(x(jz+1),nfft-jz)
        pomAll.zero_double_beg_end(x,jz,nfft);//HV pri men e taka v1.17

    xfft(c,x,nfft);

    //! This is a kludge:
    double df=DEC_SAMPLE_RATE/(double)(nadd*nfft);

    if (mode==7 || mode==8 || mode==9) //JT65abc ->mode  100
        df=DEC_SAMPLE_RATE/(double)(2*nadd*nfft);

    double tol=10.0;
    int itol=int(2.0/df);
    for (int izap = 0; izap<200; izap++)
    {//do izap=1,200
        //qDebug()<<fzap[izap];
        if (fzap[izap]==0.0) goto c10;

        int ia=(fzap[izap]-tol)/df;
        int ib=(fzap[izap]+tol)/df;
        double smax=0.0;
        int ipk=0; //!Shut up compiler warnings. -db
        //qDebug()<<ia<<ib;
        for (int i = ia+0; i<=ib+0; i++)
        {//do i=ia+1,ib+1
            //s=real(c(i))**2 + aimag(c(i))**2
            //qDebug()<<"GGGGG"<<izap<<i;
            double s=pomAll.ps_hv(c[i]);
            if (s>smax)
            {
                smax=s;
                ipk=i;
            }

        }
        //fzap(izap)=df*(ipk-1)
        fzap[izap]=df*(ipk-0);
        for (int i = ipk-itol; i<=ipk+itol; i++)
        {//do i=ipk-itol,ipk+itol
            c[i]=0.0 + 0.0*I;
        }
    }
c10:

    int ia=70.0/df;
    for (int i = 0; i<ia; i++)
        //do i=1,ia
        c[i]=0.0 + 0.0*I;

    ia=2700.0/df;
    for (int i = ia; i<nq+0; i++)
        //do i=ia,nq+1
        c[i]=0.0 + 0.0*I;

    for (int i = 1; i<nq; i++)
        //do i=2,nq
        //c(nh+2-i)=conjg(c(i))
        c[nh+1-i]=conj(c[i]);

    f2a.four2a_d2c(c,x,nh,1,-1);
    double fac=(double)1.0/nfft;
    for (int i = 0; i<jz/nadd; i++)
    {
        //do i=1,jz/nadd
        dat[i]=fac*x[i];
        //qDebug()<<dat[i];
    }

    delete [] x;
    delete [] c;
}
void DecoderMs::ps(double *dat,int dat_begin,int nfft,double*s)
{
    const int NMAX=16384+2;
    const int NHMAX=(NMAX/2)-1;
    //real dat(nfft)
    //real s(NHMAX)
    double x[NMAX];
    //complex c(0:NHMAX)
    double complex c[NHMAX];
    //equivalence (x,c)

    int nh=nfft/2;
    for (int i = 0; i<nfft; i++)
    {//do i=1,nfft
        x[i]=dat[i+dat_begin]/128.0;       //!### Why 128 ??
    }

    xfft(c,x,nfft);
    double fac=(double)1.0/nfft;
    for (int i = 0; i<nh; i++)
    {//do i=1,nh
        //s(i)=fac*(real(c(i))**2 + aimag(c(i))**2)
        s[i]=fac*pomAll.ps_hv(c[i]);
        //s[i]=fac*(creal(c[i])*creal(c[i]) + cimag(c[i])*cimag(c[i]));
    }
}
void DecoderMs::add_da_da2_da(double *a,double b_[324][558],int b_beg,int b_row,double *c,int n)
{
    for (int i = 0; i<n; i++) c[i]=a[i]+b_[b_row][i+b_beg];
}
void DecoderMs::flatten(double s2_[324][558],int nbins,int jz,double *psa,double *ref,double *birdie,double *variance)
{

    double ref2[750];                  //!Work array
    double power[750];//hv 750 e be6e sbyrkano i garmi
    double facmax;
    int kpk;
    int nsum;
    //jz=75;
	//zero_double_beg_count(power,0,750);
	//! Find power in each time block, then get median
    for (int j = 0; j<jz; j++)
    {//do j=1,jz
        double s=0.0;
        for (int i = 0; i<nbins; i++)
        {//do i=1,nbins
            s=s+s2_[j][i];
        }
        power[j]=s; //qDebug()<<s;
    }
    //pctile(power,ref2,jz,50,xmedian)
    double xmedian = pctile(power,0,ref2,jz,50);
    //xmedian = xmedian +2.0;
    //c++   ==.EQ. !=.NE. >.GT. <.LT. >=.GE. <=.LE.
    if (jz<5) goto c900;

	//! Get variance in each freq channel, using only those spectra with
	//! power below the median.

    for (int i = 0; i<nbins; i++)
    {//do i=1,nbins
        double s=0.0;
        nsum=0;
        //qDebug()<<"flatten111"<<nbins<<jz;
        for (int j = 0; j<jz; j++)
        {//do j=1,jz
            if (power[j]<=xmedian)
            {
                s=s+s2_[j][i];
                //nsum=nsum+1;
                nsum++;
            }
        }

        if (nsum==0)// no devide by zero
            nsum = 1;
        s=(double)s/nsum;
        if (s==0.0)// no devide by zero
            s = 1.0;
        double sq=0.0;
        for (int j = 0; j<jz; j++)
        {//do j=1,jz
            if (power[j]<=xmedian)
                //sq=sq + (s2(i,j)/s-1.0)**2
                sq=sq + (((s2_[j][i]/s)-1.0)*((s2_[j][i]/s)-1.0));
        }
        variance[i]=(double)sq/nsum;
    }

    //! Get grand average, and average of spectra with power below median.
    //zero(psa,nbins)
    pomAll.zero_double_beg_end(psa,0,nbins);
    //call zero(ref,nbins)
    pomAll.zero_double_beg_end(ref,0,nbins);
    nsum=0;
    for (int j = 0; j<jz; j++)
    {//do j=1,jz
        //call add(psa,s2(1,j),psa,nbins)  s2[557][323];
        //(double *a,double b[558][324],int b_row,double *c,int n)
        add_da_da2_da(psa,s2_,0,j,psa,nbins);
        if (power[j]<=xmedian)
        {
            //call add(ref,s2(1,j),ref,nbins)
            add_da_da2_da(ref,s2_,0,j,ref,nbins);//HV 0.99 be6e gre6no psa vmesto ref-> add_dd_to_d_s2(psa,s2,0,j,ref,nbins);
            //nsum=nsum+1;
            nsum++;
        }
    }
    if (nsum==0)// no devide by zero
        nsum = 1;
    for (int i = 0; i<nbins; i++)
    {//do i=1,nbins                          //!Normalize the averages
        psa[i]=(double)psa[i]/jz;
        ref[i]=(double)ref[i]/nsum;
        birdie[i]=ref[i];                   //!Copy ref into birdie
    }

    kpk=0; //!shut up compiler warnings -db
    //! Compute smoothed reference spectrum with narrow lines (birdies) removed
    for (int i = 3; i<nbins-3; i++)
    {//do i=4,nbins-3
        double rmax=-1.e10;
        for (int k = i-3; k<i+3; k++)
        {//do k=i-3,i+3                  //!Get highest point within +/- 3 bins
            //c++   ==.EQ. !=.NE. >.GT. <.LT. >=.GE. <=.LE.
            if (ref[k]>rmax)
            {
                rmax=ref[k];
                kpk=k;
            }
        }
        double sum=0.0;
        nsum=0;
        for (int k = i-3; k<i+3; k++)
        {//do k=i-3,i+3
            if (abs(k-kpk)>1)
            {
                sum=sum+ref[k];
                //nsum=nsum+1;
                nsum++;
            }
        }
        if (nsum==0)// no devide by zero
            nsum = 1;
        ref2[i]=(double)sum/nsum;
    }
    //call move(ref2(4),ref(4),nbins-6)     //!Copy smoothed ref back into ref
    move_da_to_da(ref2,3,ref,3,nbins-6);

    //call pctile(ref(4),ref2,nbins-6,50,xmedian)  //!Get median in-band level
    xmedian = pctile(ref,3,ref2,nbins-6,50);

    //! Fix ends of reference spectrum
    for (int i = 0; i<3; i++)
    {//do i=1,3
        //ref(i)=ref(4)
        //ref(nbins+1-i)=ref(nbins-3)
        ref[i]=ref[3];
        ref[nbins+0-i]=ref[nbins-3];// ?????
    }
    if (xmedian==0.0)// no devide by zero
        xmedian = 1.0;
    facmax=30.0/xmedian;
    for (int i = 0; i<nbins; i++)
    {//do i=1,nbins                          //!Flatten the 2d spectrum
        double devid=ref[i];
        if (devid==0.0)
            devid=1.0;
        double fac=xmedian/devid;
        fac=fmin(fac,facmax);
        for (int j = 0; j<jz; j++)
        {//do j=1,jz
            s2_[j][i]=fac*s2_[j][i];
            //qDebug()<<s2[i][j];
        }
        psa[i]=pomAll.db(psa[i]) + 25.0;
        ref[i]=pomAll.db(ref[i]) + 25.0;
        birdie[i]=pomAll.db(birdie[i]) + 25.0;
    }

c900: //continue;
    return;
}
void DecoderMs::move_da_to_da2(double *x,double y_[324][558],int b,int k,int n)
{
    for (int i = 0; i<n; i++) y_[k][i+b]=x[i];
}
void DecoderMs::avesp2(double *dat,int jza,int nadd,int mode,bool NFreeze,int MouseDF,int DFTolerance,double *fzap)
{
    //real dat(jza)
    //integer DFTolerance
    double psa[2048]; //2.70 old=1025 //!Ave ps, flattened and rolled off
    double ref[558];                  //!Ref spectrum, lines excised
    double birdie[558];               //!Birdie spectrum (ave-ref)
    double variance[558];
    double s2_[324][558];
    //double fzap(200)

    int iz=557;                             // !Compute the 2d spectrum
    double df=DEC_SAMPLE_RATE/2048.0;
    int nfft=nadd*1024;
    int jz=jza/nfft;
    for (int j = 0; j<jz; j++)
    {
        int k=(j-0)*nfft + 1;//k=(j-1)*nfft + 1;
        ps(dat,k,nfft,psa);
        move_da_to_da2(psa,s2_,0,j,iz);//move(psa,s2(1,j),iz);
    }
    //qDebug()<<"JZ="<<jz<<jza<<nfft<<30*DEC_SAMPLE_RATE;
    //! Flatten s2 and get psa, ref, and birdie
    //jz = 75;//HV pri jz > 90 problem

    flatten(s2_,557,jz,psa,ref,birdie,variance);
    //flatten(s2,557,80,psa,ref,birdie,variance);

    //call zero(fzap,200)
    pomAll.zero_double_beg_end(fzap,0,200);

    int ia=300/df;
    int ib=2700/df;
    int n=0;
    double fmouse=0.0;
    //c++   ==.EQ. !=.NE. >.GT. <.LT. >=.GE. <=.LE.
    if (mode==7 || mode==8 || mode==9) fmouse=1270.46+MouseDF; //JT65abc mode pri men
    if (mode==6) fmouse=1076.66+MouseDF; // JT6M mode pri men 5 v104

    for (int i = ia; i<=ib; i++)//hv hv hvv
    {//do i=ia,ib

        if (birdie[i]-ref[i]>3.0)
        {
            //qDebug()<<"b r "<<birdie[i]<<ref[i];
            double f=i*df;
            //qDebug()<<variance[i];
            //Don't zap unless Freeze is OFF or birdie is outside the "Tol" range.
            //if(NFreeze.eq.0 .or. abs(f-fmouse).gt.float(DFTolerance))
            if (NFreeze==0 || fabs(f-fmouse)>double(DFTolerance))
            {
                //if(n.lt.200 .and. variance(i-1).lt.2.5 .and. variance(i).lt.2.5.and.variance(i+1).lt.2.5)
                if (n<200 && variance[i-1]<2.5 && variance[i]<2.5 && variance[i+1]<2.5)
                {
                    //n=n+1;
                    fzap[n]=f;
                    //qDebug()<<fzap[n];
                    n++;
                }
            }
        }
    }
}
void DecoderMs::dtrim(int *dat,int count)
{
    //! Remove any transient data at start of record.
    //!  real dat(jz),dat2(jz)
    double ssq[1000];
    double sumsq=0.0;
    int nz=count/1000.0;
    int k=0;
    int ix=0;

    for (int i = 0; i<1000; i++)
    {//do i=1,1000
        double sq=0.0;
        for (int n = 0; n<nz; n++)
        {//do n=1,nz
            //k=k+1
            // IC8TEM-Claude (10/12, voce 148, revisione): in double; con l'audio JT6M al livello fisso di NbmJt6mLevel.hpp
            // (rumore 1.5e5) x*x fra int andava in overflow e dtrim azzerava il primo secondo del periodo
            double x=dat[k];
            sq=sq + x*x;
            k++;
        }
        ssq[i]=sq;
        sumsq=sumsq+sq;
    }

    double avesq=sumsq/1000.0;
    int ichk=DEC_SAMPLE_RATE/nz;

    for (ix = ichk; ix>=0; ix--)
    {//do i=ichk,1,-1
        //c++   ==.EQ. !=.NE. >.GT. <.LT. >=.GE. <=.LE.
        //qDebug()<<ix;
        if (ssq[ix]<(avesq/3.0) || ssq[ix]>(3.0*avesq))
            goto c10;
    }
    ix=0;

c10: //continue;
    int ia=(ix+1)*nz;
    //qDebug()<<ia<<nz;

    //  if(i.eq.1) ia=1
    if (ix==0)
        ia=0;

    //if(ia.gt.1)
    if (ia>0)
    {
        //dat(1:ia)=0               //!Zero the bad data
        for (int j = 0; j<ia; j++)
            dat[j]=0;
    } //qDebug()<<ia;
}
void DecoderMs::SetZapData(int *dat, int count)
{
    if (thred_busy || count<=128) return; //2.70 0ld=if (thred_busy || count<=0) return; // vazno pazi ot crash -> count_q<=0
    s_zap_count = fmin(fmin(30*DEC_SAMPLE_RATE,count), 12000*31);//IC8TEM-Claude T1 (4/12): mai oltre i buffer da 31 s //2.70 old=s_zap_count = fmin(60*DEC_SAMPLE_RATE,count);//1.36
    s_zap_in.resize(12000*31);
    s_zap_dat.resize(12000*31);
    for (int i = 0; i<s_zap_count; i++) s_zap_in[i] = dat[i];
}
void DecoderMs::CalcZapDat()
{
    double sum=0.0;
    for (int i = 0; i<s_zap_count; i++) sum=sum+s_zap_in[i];
    int nave=int(sum/(double)s_zap_count);
    for (int i = 0; i<s_zap_count; i++)
    {
        s_zap_in[i]=s_zap_in[i]-nave; //raw[i]=raw[i]-nave;
    }
    //c++   ==.EQ. !=.NE. >.GT. <.LT. >=.GE. <=.LE.
    if (s_zap_count>14*DEC_SAMPLE_RATE) dtrim(s_zap_in.data(),s_zap_count);//kogato e celia region ili >14s
    sum=0.0;
    for (int i = 0; i<s_zap_count; i++)//!Convert raw data from i*2 to real, remove DC
    {
        s_zap_dat[i]=(double)s_zap_in[i]*0.000390625; //2.70 =0.000390625 from 24-bit, old=0.1
        sum+=s_zap_dat[i];
    } //qDebug()<<s_zap_count<<sum;
    if (s_zap_count==0) s_zap_count=1;// no devide by zero
    double ave=sum/(double)s_zap_count;
    for (int j = 0; j<s_zap_count; j++) s_zap_dat[j]=(double)s_zap_dat[j]-ave;
}
//#include <QTime>
static bool have_dec0_ = false;
void DecoderMs::StrtDecode()
{
    if (s_f_rtd || s_mode==11 || s_mode==13 || s_mode==18 || allq65)//ft8 ft4 q65
        usleep(20000);  //1.30 important time>10ms 20000us=20ms slab PC pri auto decode da zabavi malko pri postoqnno decodirane hv
    else
        usleep(100000); //1.30 important time>10ms 100000us=100ms slab PC pri auto decode da zabavi malko pri postoqnno decodirane hv

    double sq=0.0;
    //double degrade = 1.0;
    int nforce = 1;//force_decode
    bool pick;

    if ((s_mode!=0 && s_mode!=7 && s_mode!=8 && s_mode!=9 && s_mode!=10 && s_mode!=11 && s_mode!=12 &&
            s_mode!=13 && !allq65) && s_nzap) //1.52 msk144 JT65abc ft8 pi4 ft4  no zap
    {//if(mode.ne.2 .and. nzap.ne.0) then // nzap e check box
        //qDebug()<<"2ZAP Start";
        double fzap[200];//pri men ne se izpolzva jt65-jt4
        pomAll.zero_double_beg_end(fzap,0,200);

        bool nfrz=false;// e chesk box Freeze
        int MouseDF = 0;
        //if(mode==1) nfrz=0;//neznam
        //c++   ==.EQ. !=.NE. >.GT. <.LT. >=.GE. <=.LE.

        if (s_mousebutton==0 && s_static_dat_count>100000)//mousebutton Left=1, Right=3 fullfile=0 rtd=2
        {
            avesp2(static_dat0,s_static_dat_count,2,s_mode,nfrz,MouseDF,G_DfTolerance,fzap);
        }
        else if (s_zap_count>100000)
        {
            //qDebug()<<"ZAP Start";
            CalcZapDat();
            //qDebug()<<"ZAP Calc"<<s_zap_count;
            avesp2(s_zap_dat.data(),s_zap_count,2,s_mode,nfrz,MouseDF,G_DfTolerance,fzap);

        }
        int nadd=1;
        //qDebug()<<"ZAP BZAP"<<s_static_dat_count;
        bzap(static_dat0,s_static_dat_count,nadd,s_mode,fzap);//fzap
    }

    sq=0.0;
    for (int j = 0; j<s_static_dat_count; j++)
    {   //!Compute power level for whole array
        sq=sq + static_dat0[j]*static_dat0[j];
    }
    double avesq=(double)sq/s_static_dat_count;
    s_basevb=pomAll.db(avesq) - 44.0;    //!Base power level
    if (avesq==0.0) goto c900;

    pick = false;
    if (s_mousebutton != 0)//mousebutton Left=1, Right=3 fullfile=0 rtd=2
        pick = true; //!This is a mouse-picked decoding
    if (!pick && nforce==0 && (s_basevb<-15.0 || s_basevb>20.0)) goto c900;

    if (s_mode == 0 || s_mode == 12)//msk144 msk144ms
    {
        bool f_mskms = false;
        if (s_mode == 12) f_mskms = true;//msk144ms            
        if (s_f_rtd) msk_144_40_rtd(static_dat0,s_static_dat_count,s_in_istart,f_mskms);
        else msk_144_40_decode(static_dat0,s_static_dat_count,s_in_istart,f_mskms);
    }
    else if (s_mode == 11)//one thread ft8
    {                
        if (f_dec_sfox) { if (DecSFox) DecSFox->sfox_decode(static_dat0,s_f00,s_f01,s_nfqso_all,have_dec0_); }
        else { if (DecFt8_0) DecFt8_0->ft8_decode(static_dat0,s_static_dat_count,s_f00,s_f01,s_nfqso_all,have_dec0_,id3decFt,s_f00,s_f01); }        
        ResetDupThr();
        goto c990;
    }
    else if (s_mode == 13)//ft4
    {
        { if (DecFt4_0) DecFt4_0->ft4_decode(static_dat0,s_f00,s_f01,s_f00,s_f01,s_nfqso_all,have_dec0_); }
        ResetDupThr();
        goto c990;
    }
    else if (s_mode == 18)//ft4
    {
        { if (DecFt2_0) DecFt2_0->ft2_decode(static_dat0,s_f00,s_f01,s_f00,s_f01,s_nfqso_all,have_dec0_); }
        ResetDupThr();
        goto c990;
    }
    else if (allq65)//q65
    {
        { if (DecQ65) DecQ65->q65_decode(static_dat0,s_f00,s_f01,s_nfqso_all,s_mode,have_dec0_); }
        if (is_thrTime)
        {       	
            if (have_dec0_)
            {
                ftmp =(float)thrTime->elapsed()*0.001;
                emit EmitTimeElapsed(ftmp);
            }
            delete thrTime;
            is_thrTime = false;
        }
        id3decFt = 0;
        //ResetDupThr();
        //goto c990;
    }
    else if (s_mode == 1 || s_mode == 2 || s_mode == 3)//jtms fsk144 fsk315
    {
        if (s_mode == 2 || s_mode == 3)//fsk441 fsk315
        {
            double sigma = 0.0;
            spec2d(static_dat0,s_static_dat_count,sigma);
            //c++   ==.EQ. !=.NE. >.GT. <.LT. >=.GE. <=.LE.
            //if(sigma<0.0) basevb=-99.0;
            //qDebug()<<"sigma1"<<sigma;
            if (sigma<0.0)
                goto c900;
            //qDebug()<<"sigma2"<<sigma;
        }
        wsjt1_mtdecode(static_dat0,s_static_dat_count,pick);//30sec static dufer for decode
    }
    else if (s_mode == 4)//iskat-a
    {
        int	mode4=1;
        wsjt1_iscat(static_dat0,s_static_dat_count,mode4,pick);
    }
    else if (s_mode == 5)//iskat-b
    {
        int	mode4=2;
        wsjt1_iscat(static_dat0,s_static_dat_count,mode4,pick);
    }
    else if (s_mode == 6)//jt6m
        wsjt1_jt6m(static_dat0,s_static_dat_count,s_basevb);
    else if (s_mode == 7)//jt65a
    {
        //int n2pass = 1;
        //int mode65 = 1;
        jt65_decode(static_dat0,s_static_dat_count,1);
    }
    else if (s_mode == 8)//jt65b
        jt65_decode(static_dat0,s_static_dat_count,2);
    else if (s_mode == 9)//jt65c
        jt65_decode(static_dat0,s_static_dat_count,4);
    else if (s_mode == 10)//pi4
        pi4_decode(static_dat0,s_static_dat_count);//for test

c900:
    f2a.DestroyPlansAll(false);
    emit EmitDecodeInProgresPskRep(false);
    //qDebug()<<"1-DestroyPlansAll";
c990:  //2.40
    if (s_end_rtd)
    {
        if (ss_msk144ms && s_f_rtd) EndRtdPeriod();
        emit EmitDecode(false,0);
    }
    else emit EmitDecode(false,2);

    if (is_ftBuff)
    {
        usleep(25000);
        thred_busy = false;
        SETftBuff();
    }
    else thred_busy = false;
    //qDebug()<<"One Thread False thred_busy";
}
// IC8TEM-Claude (20/12, voce 551): il thread si stacca da solo all'inizio (prima pthread_detach (pt->th) alla fine,
// lettura dell'oggetto dopo thred_busy = false) e l'ultima cosa che fa sull'oggetto e' scendere nel contatore
// (22/12: anche il conto di tutto il processo, per la chiusura: i decoder gia' staccati dal motore non li vede nessuno)
static std::atomic<int> nbm_all_live_threads_ {0};
int DecoderMs::nbmAllLiveThreads()
{
    return nbm_all_live_threads_.load();
}
int (*DecoderMs::nbm_create_thread)(pthread_t *, void *(*)(void *), void *) = mshv_pthread_create;   // voce 713
int DecoderMs::nbmStartThread(pthread_t *thr, void *(*fn)(void *))
{
    nbm_live_threads_.fetch_add(1);
    nbm_all_live_threads_.fetch_add(1);
    int const r = nbm_create_thread(thr, fn, (void*)this);
    if (r != 0) nbmThreadEnd();
    return r;
}
// IC8TEM-Claude (23/12, voce 713, IC8TEM: «Sì, falla»; Mac di IK0LYL): il sistema non da' il thread, o non gli da' la pila che
// serve (lib/nbm_thread_stack.h). Si perde il periodo, non NBMODES: riga nel registro, cronometro fermo (se no il periodo
// dopo contava anche il tempo di questo) e fine segnalata come a decodifica finita, o chi aspetta il periodo resta fermo
void DecoderMs::nbmPeriodSkipped(int err)
{
    nbm_period_lost_ = true;
    if (is_thrTime)
    {
        delete thrTime;
        is_thrTime = false;
    }
    id3decFt = 0;
    thred_busy = false;
    emit EmitDecodeInProgresPskRep(false);
    emit EmitDecode(false,0);
    // per ultima: se anche la memoria per la riga manca, il motore e' gia' libero e la fine segnalata
    try { if (nbm_log) nbm_log(QStringLiteral("MSHV: il sistema non da' la memoria al thread di decodifica (errore %1), periodo saltato").arg(err)); } catch (...) {}
}
void DecoderMs::nbmThreadEnd()
{
    nbm_live_threads_.fetch_sub(1);     // da qui in poi l'oggetto si puo' cancellare
    nbm_all_live_threads_.fetch_sub(1); // statico: non tocca piu' l'oggetto
}
void *DecoderMs::ThreadDecode(void *argom)
{
    pthread_detach(pthread_self()); // inportant delete thread memory
    DecoderMs* pt = (DecoderMs*)argom;
    // IC8TEM-Claude (22/12, voce 551, revisione avversaria): un'eccezione che esce da un thread chiude il programma
    // (std::terminate). Se la memoria finisce durante una decodifica si perde quel periodo, non NBMODES (salvo che
    // finisca dentro FFTW: quella libreria chiude da sola il programma). La fine si segnala lo stesso, o chi aspetta il
    // periodo resta fermo; pthread_exit resta fuori dal try (su Linux e' un'eccezione)
    try
    {
        pt->StrtDecode();
    }
    catch (...)
    {
        try { if (nbm_log) nbm_log(QStringLiteral("MSHV: decodifica interrotta da un errore interno (memoria finita?), periodo perso")); } catch (...) {}
        // terza revisione: anche l'elenco dei doppioni e il timer ripartono da capo, come a fine decodifica (emette anche
        // EmitDecodeInProgresPskRep): senza, il periodo dopo scartava come doppie le righe gia' mostrate da questo
        pt->nbm_period_lost_ = true; // voce 713
        pt->id3decFt = 100;
        try { pt->ResetDupThr(); } catch (...) {}
        try { emit pt->EmitDecode(false,0); } catch (...) {}
        pt->thred_busy = false;
    }
    pt->nbmThreadEnd();
    pthread_exit(NULL);
    return NULL;
}
/*void DecoderMs::SetDecodetTextFt(QStringList list)
{
    bool ldupe = false;
    QString message = list.at(4);

    QString sf1 = list.at(7);
    int f1 = sf1.toInt();
    int f1tool = 6;
    if (s_mode == 13) f1tool = 10;

    for (int id = 0; id < dup_camsgf_thr; ++id)
    {
        if (message==dup_amsgs_thr[id] && abs(dup_afs_thr[id]-f1)<f1tool)
        {
            //qDebug()<<"FT DEC Dupe="<<message<<abs(dup_afs_thr[id]-f1)<<list.at(1);
            ldupe=true;
            break;
        }
    }
    if (ldupe) return;

    dup_amsgs_thr[dup_camsgf_thr]=message;
    dup_afs_thr[dup_camsgf_thr]=f1;
    if (dup_camsgf_thr < (MAXDUPMSGTHR-1)) dup_camsgf_thr++;

    QString tstr = message;//list.at(4);
    tstr.remove("<");//v2 protokol 2.02
    tstr.remove(">");//v2 protokol 2.02
    QStringList tlist = tstr.split(" ");
    bool fmyc = false;
    for (int x = 0; x<tlist.count(); ++x)
    {
        if (tlist.at(x)==s_MyBaseCall || tlist.at(x)==s_MyCall)//2.02
        {
            fmyc = true;
            break;
        }
    }
    bool forme = false;
    if (abs((int)s_nfqso_all-(int)f1)<=10 || fmyc)
    {
        emit EmitDecodetTextRxFreq(list,true,true);//1.60= true no emit other infos from decode list2 s_fopen
        forme = true;
    }

    emit EmitDecodetText(list,s_fopen,forme);//2.43
    //qDebug()<<"AlFreq"<<list;
}
void DecoderMs::SetDecodetTextQ65(QStringList list)//,bool to2list
{
    QString message = list.at(4);
    QString sf1 = list.at(7);
    int f1 = sf1.toInt();

    QString tstr = message;
    tstr.remove("<");
    tstr.remove(">");
    QStringList tlist = tstr.split(" ");
    bool fmyc = false;
    //if (to2list)
    //{
    for (int x = 0; x<tlist.count(); ++x)
    {
        if (tlist.at(x)==s_MyBaseCall || tlist.at(x)==s_MyCall)//2.02
        {
            fmyc = true;
            break;
        }
    }
    if (abs((int)s_nfqso_all-(int)f1)<=10 || fmyc)
    {
        emit EmitDecodetTextRxFreq(list,true,true);//1.60= true no emit other infos from decode list2 s_fopen
    }
    //}
    emit EmitDecodetText(list,s_fopen,true);//2.43
}*/
//bool kkk = false;
//QElapsedTimer ttt;
void DecoderMs::SetDecodetTextFtQ65(QStringList list)//2.66
{
    QString message = list.at(4);
    QString sf1 = list.at(7);
    int f1 = sf1.toInt();
    if (s_mode==11 || s_mode==13 || s_mode==18)//ft8/4
    {
        bool ldupe = false;
        int f1tool = 6;
        if (s_mode==13) f1tool = 10;
        if (s_mode==18) f1tool = 20;
        for (int id = 0; id < dup_camsgf_thr; ++id)
        {
            if (message==dup_amsgs_thr[id] && abs(dup_afs_thr[id]-f1)<f1tool)
            {
                ldupe = true;
                break;
            }
        }
        if (ldupe) return;
        dup_amsgs_thr[dup_camsgf_thr]=message;
        dup_afs_thr[dup_camsgf_thr]=f1;
        if (dup_camsgf_thr < (MAXDUPMSGTHR-1)) dup_camsgf_thr++;
    }
    QString tstr = message;  //if (kkk) qDebug()<<"D="<<message<<list.at(5)<<ttt.elapsed();
    tstr.remove("<");
    tstr.remove(">");
    QStringList tlist = tstr.split(" ");
    bool fmyc = false;
    for (int x = 0; x<tlist.count(); ++x)
    {
        if (tlist.at(x)==s_MyBaseCall || tlist.at(x)==s_MyCall)//2.02
        {
            fmyc = true;
            break;
        }
    }
    bool forme = false;
    if (abs((int)s_nfqso_all-(int)f1)<=10 || fmyc)
    {
        emit EmitDecodetTextRxFreq(list,true,true);//1.60= true no emit other infos from decode list2 s_fopen
        forme = true;
    }
    if (allq65) forme = true;
    emit EmitDecodetText(list,s_fopen,forme); //qDebug()<<message<<f1;
}
void DecoderMs::CreateStartTimerthr()
{
    thrTime = new QElapsedTimer();
    is_thrTime = true;
    thrTime->start(); //qDebug()<<"CreateTimer++++++";
}
static bool have_dec1_ = false;
static bool have_dec2_ = false;
static bool have_dec3_ = false;
static bool have_dec4_ = false;
static bool have_dec5_ = false;
static bool have_decALL3_ = false;
static bool thr_only_one_color = true;
void DecoderMs::ResetDupThr()
{
    //static bool have_decALL3_ = false; <- no use
    if (have_dec0_ || have_dec1_ || have_dec2_ || have_dec3_  || have_dec4_ || have_dec5_) have_decALL3_ = true;
    //qDebug()<<"1-DestroyPlansAll"<<have_decALL3_<<id3decFt;
    if (id3decFt>2)
    {
        if (is_thrTime)
        {
            if (have_decALL3_)
            {
                ftmp =(float)thrTime->elapsed()*0.001;
                emit EmitTimeElapsed(ftmp);
            }
            delete thrTime;
            is_thrTime = false; //qDebug()<<"DeleteTimer------";
        }

        //kkk = true; ttt.start();
        //qDebug()<<"11 RESET ---------------------------";
        usleep(60000);//46-50ms 2.70 wait for slower emmited signal/slots to ignore dupes
        //qDebug()<<"22 RESET ---------------------------";
        id3decFt = 0;
        dup_camsgf_thr = 0;

        thr_only_one_color = true;//2.56
        { if (DecFt8_0) DecFt8_0->SetNewP(true); }
        { if (DecFt8_1) DecFt8_1->SetNewP(true); }
        { if (DecFt8_2) DecFt8_2->SetNewP(true); }
        { if (DecFt8_3) DecFt8_3->SetNewP(true); }
        { if (DecFt8_4) DecFt8_4->SetNewP(true); }
        { if (DecFt8_5) DecFt8_5->SetNewP(true); }

        f2a.DestroyPlansAll(false);
        emit EmitDecodeInProgresPskRep(false);
        have_decALL3_ = false; //qDebug()<<"END-DestroyPlansAll"<<ddd;  ddd = 0;
        { if (DecFt8_0) DecFt8_0->SetEndPStaticAll(); }//2.76.5
    }
}//2.56 stop  static bool thr_only_one_color = true;
void DecoderMs::ThrSetBackColor()
{
    if (thr_only_one_color)
    {
        thr_only_one_color = false;
        SetBackColor();
    }
}
void DecoderMs::SetBackColorQ65()
{
    SetBackColor();
}
static bool end_dec0_ = true;
static bool end_dec1_ = true;
static bool end_dec2_ = true;
static bool end_dec3_ = true;
static bool end_dec4_ = true;
static bool end_dec5_ = true;
void DecoderMs::TryEndThr()
{
    if (!end_dec0_ || !end_dec1_ || !end_dec2_ || !end_dec3_ || !end_dec4_ || !end_dec5_) return;
    ResetDupThr();  
    emit EmitDecode(false,0); 
    if (is_ftBuff)
    {
        usleep(25000);
        thred_busy = false;
        SETftBuff();
    }
    else thred_busy = false;
    //qDebug()<<"Multy Thread False thred_busy";
}
static double _f00_ = 200;
static double _f01_ = 700;
void DecoderMs::StrtDec0()
{
    usleep(17000); //qDebug()<<"0";
    if      (s_mode == 11) { if (DecFt8_0) DecFt8_0->ft8_decode(static_dat0,s_static_dat_count,_f00_,_f01_,s_nfqso_all,have_dec0_,id3decFt,s_f00,s_f01); }
    else if (s_mode == 13) { if (DecFt4_0) DecFt4_0->ft4_decode(static_dat0,_f00_,_f01_,s_f00,s_f01,s_nfqso_all,have_dec0_); }
    else if (s_mode == 18) { if (DecFt2_0) DecFt2_0->ft2_decode(static_dat0,_f00_,_f01_,s_f00,s_f01,s_nfqso_all,have_dec0_); }
    end_dec0_ = true;
    TryEndThr();
}
static double _f02_ = 1200;
#define CORFT8 60.0
#define CORFT4 100.0
#define CORFT2 200.0
void DecoderMs::StrtDec1()
{
    usleep(18000); //qDebug()<<"1";
    if      (s_mode == 11) { if (DecFt8_1) DecFt8_1->ft8_decode(static_dat1.data(),s_static_dat_count,(_f01_-CORFT8),_f02_,s_nfqso_all,have_dec1_,id3decFt,s_f00,s_f01); }
    else if (s_mode == 13) { if (DecFt4_1) DecFt4_1->ft4_decode(static_dat1.data(),(_f01_-CORFT4),_f02_,s_f00,s_f01,s_nfqso_all,have_dec1_); }
    else if (s_mode == 18) { if (DecFt2_1) DecFt2_1->ft2_decode(static_dat1.data(),(_f01_-CORFT2),_f02_,s_f00,s_f01,s_nfqso_all,have_dec1_); }
    end_dec1_ = true;
    TryEndThr();
}
static double _f03_ = 1700;
void DecoderMs::StrtDec2()
{
    usleep(19000); //qDebug()<<"2";
    if      (s_mode == 11) { if (DecFt8_2) DecFt8_2->ft8_decode(static_dat2.data(),s_static_dat_count,(_f02_-CORFT8),_f03_,s_nfqso_all,have_dec2_,id3decFt,s_f00,s_f01); }
    else if (s_mode == 13) { if (DecFt4_2) DecFt4_2->ft4_decode(static_dat2.data(),(_f02_-CORFT4),_f03_,s_f00,s_f01,s_nfqso_all,have_dec2_); }
    else if (s_mode == 18) { if (DecFt2_2) DecFt2_2->ft2_decode(static_dat2.data(),(_f02_-CORFT2),_f03_,s_f00,s_f01,s_nfqso_all,have_dec2_); }
    end_dec2_ = true;
    TryEndThr();
}
static double _f04_ = 2200;
void DecoderMs::StrtDec3()
{
    usleep(20000); //qDebug()<<"3";
    if      (s_mode == 11) { if (DecFt8_3) DecFt8_3->ft8_decode(static_dat3.data(),s_static_dat_count,(_f03_-CORFT8),_f04_,s_nfqso_all,have_dec3_,id3decFt,s_f00,s_f01); }
    else if (s_mode == 13) { if (DecFt4_3) DecFt4_3->ft4_decode(static_dat3.data(),(_f03_-CORFT4),_f04_,s_f00,s_f01,s_nfqso_all,have_dec3_); }
    else if (s_mode == 18) { if (DecFt2_3) DecFt2_3->ft2_decode(static_dat3.data(),(_f03_-CORFT2),_f04_,s_f00,s_f01,s_nfqso_all,have_dec3_); }
    end_dec3_ = true;
    TryEndThr();
}
static double _f05_ = 2700;
void DecoderMs::StrtDec4()
{
    usleep(21000); //qDebug()<<"4";
    if      (s_mode == 11) { if (DecFt8_4) DecFt8_4->ft8_decode(static_dat4.data(),s_static_dat_count,(_f04_-CORFT8),_f05_,s_nfqso_all,have_dec4_,id3decFt,s_f00,s_f01); }
    else if (s_mode == 13) { if (DecFt4_4) DecFt4_4->ft4_decode(static_dat4.data(),(_f04_-CORFT4),_f05_,s_f00,s_f01,s_nfqso_all,have_dec3_); }
    else if (s_mode == 18) { if (DecFt2_4) DecFt2_4->ft2_decode(static_dat4.data(),(_f04_-CORFT2),_f05_,s_f00,s_f01,s_nfqso_all,have_dec3_); }
    end_dec4_ = true;
    TryEndThr();
}
static double _f06_ = 3200;
void DecoderMs::StrtDec5()
{
    usleep(22000); //qDebug()<<"5";
    if      (s_mode == 11) { if (DecFt8_5) DecFt8_5->ft8_decode(static_dat5.data(),s_static_dat_count,(_f05_-CORFT8),_f06_,s_nfqso_all,have_dec4_,id3decFt,s_f00,s_f01); }
    else if (s_mode == 13) { if (DecFt4_5) DecFt4_5->ft4_decode(static_dat5.data(),(_f05_-CORFT4),_f06_,s_f00,s_f01,s_nfqso_all,have_dec3_); }
    else if (s_mode == 18) { if (DecFt2_5) DecFt2_5->ft2_decode(static_dat5.data(),(_f05_-CORFT2),_f06_,s_f00,s_f01,s_nfqso_all,have_dec3_); }
    end_dec5_ = true;
    TryEndThr();
}
void *DecoderMs::ThrDec0(void *argom)
{
    pthread_detach(pthread_self()); // voce 551
    DecoderMs* pt = (DecoderMs*)argom;
    pt->StrtDec0();
    pt->nbmThreadEnd(); // voce 551
    pthread_exit(NULL);
    return NULL;
}
void *DecoderMs::ThrDec1(void *argom)
{
    pthread_detach(pthread_self()); // voce 551
    DecoderMs* pt = (DecoderMs*)argom;
    pt->StrtDec1();
    pt->nbmThreadEnd(); // voce 551
    pthread_exit(NULL);
    return NULL;
}
void *DecoderMs::ThrDec2(void *argom)
{
    pthread_detach(pthread_self()); // voce 551
    DecoderMs* pt = (DecoderMs*)argom;
    pt->StrtDec2();
    pt->nbmThreadEnd(); // voce 551
    pthread_exit(NULL);
    return NULL;
}
void *DecoderMs::ThrDec3(void *argom)
{
    pthread_detach(pthread_self()); // voce 551
    DecoderMs* pt = (DecoderMs*)argom;
    pt->StrtDec3();
    pt->nbmThreadEnd(); // voce 551
    pthread_exit(NULL);
    return NULL;
}
void *DecoderMs::ThrDec4(void *argom)
{
    pthread_detach(pthread_self()); // voce 551
    DecoderMs* pt = (DecoderMs*)argom;
    pt->StrtDec4();
    pt->nbmThreadEnd(); // voce 551
    pthread_exit(NULL);
    return NULL;
}
void *DecoderMs::ThrDec5(void *argom)
{
    pthread_detach(pthread_self()); // voce 551
    DecoderMs* pt = (DecoderMs*)argom;
    pt->StrtDec5();
    pt->nbmThreadEnd(); // voce 551
    pthread_exit(NULL);
    return NULL;
}
void DecoderMs::SETftBuff()
{
    if (thred_busy) return;
    if (is_stat_ftb[0])
    {
        fromBufFt = true; //qDebug()<<"strt 5";
        SetDecode(stat_1ftb,c_stat_ftb[0],s_timeftb[0],0,s_mousebftb[0],false,true,s_fopenftb[0]);
        is_stat_ftb[0] = false;
    }
    else if (is_stat_ftb[1])
    {
        fromBufFt = true; //qDebug()<<"strt 6";
        SetDecode(stat_2ftb,c_stat_ftb[1],s_timeftb[1],0,s_mousebftb[1],false,true,s_fopenftb[1]);
        is_stat_ftb[1] = false;
    }
    if (!is_stat_ftb[0] && !is_stat_ftb[1])
    {
        is_ftBuff = false; //qDebug()<<"STOP TIMM";
    }
} 
void DecoderMs::SetDecode(int *raw,int count_q,QString time,int t_istart,int mousebutton,bool f_rtd,bool end_rtd,bool ffopen)//1.27 psk rep   fopen bool true    false no file open
{
	//int raw[200000];
	//for (int i = 0; i<count_q; ++i) raw[i]=0;    		
    //printf("Limit=%d Count=%d\n",(int)(6*DEC_SAMPLE_RATE),count_q);
    if (!fromBufFt) nbmApplyNextMode(); // voce 551: modo chiesto durante la decodifica precedente
    if (count_q<1024) return; //2.76.2=1024 2.69=512 min samples 2.51 200, old=100 msk144=7000
    if (s_mode == 11)
    {
        bool t_busy = thred_busy;
        if (is_ftBuff) t_busy = true; //click to display no in -> mousebutton>3
        if (mousebutton>3 && !fromBufFt && t_busy && (!is_stat_ftb[0] || !is_stat_ftb[1]))
        {
            if (count_q<6*DEC_SAMPLE_RATE) return;//tf8 minimum
            if (count_q > 186000) count_q = 186000;
            if (!is_stat_ftb[0] && mousebutton==5)
            {
                is_stat_ftb[0]=true;
                c_stat_ftb[0] = count_q;
                s_mousebftb[0] = mousebutton;
                s_fopenftb[0] = ffopen;
                s_timeftb[0] = time;
                for (int i = 0; i<count_q; ++i) stat_1ftb[i]=raw[i];
                //qDebug()<<"1 SAVE----"<<(mousebutton-3);
            }
            else if (!is_stat_ftb[1] && mousebutton==6)
            {
                is_stat_ftb[1]=true;
                c_stat_ftb[1] = count_q;
                s_mousebftb[1] = mousebutton;
                s_fopenftb[1] = ffopen;
                s_timeftb[1] = time;
                for (int i = 0; i<count_q; ++i) stat_2ftb[i]=raw[i];
                if (!is_thrTime) CreateStartTimerthr();
                //qDebug()<<"2 SAVE----"<<(mousebutton-3);
            }
            if (!is_ftBuff) is_ftBuff = true;
            //qDebug()<<"NOTACT----------------------------------";
            return;
        }
    }
    //if (fromBufFt) qDebug()<<"BUF DECODE --->"<<mousebutton-3<<thred_busy;
    //else qDebug()<<"DECODE"<<mousebutton-3<<thred_busy;
    if (fromBufFt) fromBufFt = false;

    if (thred_busy)
    {
		//qDebug()<<"thred_busy";
    	return;
   	}
    // IC8TEM-Claude T1 (4/12): qui nessun thread di questo decoder e' attivo (thred_busy falso): si creano, solo se
    // servono, i decoder dei thread 1-5 (SetThrLevel>1) e SuperFox (SetMsh>0) prima dei pthread_create.
    // In NBMODES entrambe le condizioni sono false: nessun oggetto creato, solo due confronti.
    if (s_mode == 11 || s_mode == 13 || s_mode == 18) nbmEnsureSubDecoders (s_mode, true);
    int static_dat_max = 0;
    f_dec_sfox = false;//2.76
    s_time = time;//2.76
    //////////// Minimum Count For Decode from mode in 1.46 realy this is from second display data ////////////
    if (s_mode == 7 || s_mode == 8 || s_mode == 9 || s_mode == 10)//10sec min pi4 full 24s  jt65abc full 50s (RRR RO 73 on 5s)
    {
        if (count_q<10*DEC_SAMPLE_RATE) return;
        s_static_dat_count = fmin(60*DEC_SAMPLE_RATE,count_q);//max 60sec jt65abc pi4
    }
    else if (s_mode == 11) //4 esc min ft8 full 15s
    {
        if (count_q<6*DEC_SAMPLE_RATE)
        {
            //qDebug()<<"Except Three-stage Decoding FT8="<<count_q<<(mousebutton-3);
            if (mousebutton == 6)
            {
                id3decFt = 3;
                ResetDupThr(); //single thread end=ResetDupThr();
                //TryEndThr(); //multy trhead end=TryEndThr();
            }
            return;
        }
        static_dat_max = 16*DEC_SAMPLE_RATE;//=192000
        s_static_dat_count = fmin(static_dat_max,count_q);//max 15sec ft8               
        if (id_mshf>0)//2.76sf res=0 (even first), or res=1 (odd second)
        {
        	 if (!DecFt8_0->ft8_even_odd(s_time)) f_dec_sfox = true;
       	}      
    }
    else if (s_mode == 13) //ft4 2.35=8s
    {
        if (count_q<4*DEC_SAMPLE_RATE) return;
        static_dat_max = 8*DEC_SAMPLE_RATE;
        s_static_dat_count = fmin(static_dat_max,count_q);
    }
    else if (s_mode == 18) //ft4 2.35=8s
    {
        if (count_q<2*DEC_SAMPLE_RATE) return;
        static_dat_max = 4*DEC_SAMPLE_RATE;
        s_static_dat_count = fmin(static_dat_max,count_q);
    }
    else if (allq65) //q65
    {
        if (count_q<8*DEC_SAMPLE_RATE) return;
        static_dat_max = 120*DEC_SAMPLE_RATE;
        s_static_dat_count = fmin(static_dat_max,count_q);
    }
    else s_static_dat_count = fmin(30*DEC_SAMPLE_RATE,count_q);//max 30sec static dufer for decode thread        
    //////////// END Minimum Count For Decode from mode in 1.46 realy this is from second display data ////////
    nbm_period_lost_ = false; // voce 713
    thred_busy = true;//critical -> hv need to be after all return

    //kkk = false;
    //2.39 mousebutton Left=1, Right=3 fullfile=0 rtd=2 ft8=4,5,6
    //2.39 for thread, normal and mouse click decode ft8/4
    if (s_mode == 11 && mousebutton > 3)
    {
        id3decFt = (mousebutton-3);
        if (mousebutton==6 && !is_thrTime) CreateStartTimerthr();//hv inportent
    }
    else
    {
        id3decFt = 100;
        if ((s_mode == 11 || s_mode == 13 || s_mode == 18 || allq65) && !is_thrTime) CreateStartTimerthr();
    }
	//qDebug()<<"DECODE -------"<<72000<<"<"<<s_static_dat_count;
    //qDebug()<<"Decode C="<<s_static_dat_count<<(double)s_static_dat_count/12000.0<<mousebutton;

    s_fopen = ffopen;
    emit EmitDecodeInProgresPskRep(true);

    if (f_rtd) emit EmitDecode(true,2);//dec_state no=0 dec=1 rtddec=2
    else 	   emit EmitDecode(true,1);//dec_state no=0 dec=1 rtddec=2

    s_in_istart = (double)t_istart;
    //s_time = time;
    s_mousebutton = mousebutton; //mousebutton Left=1, Right=3 fullfile=0 rtd=2 ft8=4,5,6
    for (auto * d : {DecFt8_0, DecFt8_1, DecFt8_2, DecFt8_3, DecFt8_4, DecFt8_5}) if (d) d->SetStDecode(time,mousebutton,s_fopen); // voce 551: l'ora e' di ogni decoder
    for (auto * d : {DecFt4_0, DecFt4_1, DecFt4_2, DecFt4_3, DecFt4_4, DecFt4_5}) if (d) d->SetStDecode(time,mousebutton,s_fopen); // voce 551: l'ora e' di ogni decoder
    for (auto * d : {DecFt2_0, DecFt2_1, DecFt2_2, DecFt2_3, DecFt2_4, DecFt2_5}) if (d) d->SetStDecode(time,mousebutton,s_fopen); // voce 551: l'ora e' di ogni decoder
    { if (DecQ65) DecQ65->SetStDecode(time,mousebutton,s_fopen); }//2.72 for ap pileup
    { if (DecSFox) DecSFox->SetStDecode(time,mousebutton,s_fopen); }

    s_f_rtd = f_rtd;
    s_end_rtd = end_rtd;
	
    double sum=0.0; //int mmm=0;
    for (int i = 0; i<s_static_dat_count; ++i) //2.71
    {
        sum=sum+raw[i];
        //if (mmm<raw[i]) mmm=raw[i];
        //if (sum >  1147483647.0) qDebug()<<sum;  //test 32bit limit 2147483647
        //if (sum < -1147483648.0) qDebug()<<sum;
    }//qDebug()<<"MAX="<<QString("%1").arg(mmm);

    int smpl = 14500;
    bool fade = false;
    if (s_mode == 11)
    {
		fade = true;
		if (f_dec_sfox) smpl = 100;//200;//5500;//9750;//250 3500;//
   	}
    if (s_mode == 13) 
    {
    	fade = true;
    	smpl = 12500;
   	}  
   	if (s_mode == 18) 
    {
    	fade = true;
    	smpl = 6000;
   	}   
    double st_smpl = 1.0/(double)smpl;
    double kv_smpl = 0.0;
    int nave=int((double)sum/(double)s_static_dat_count);
    for (int i = 0; i<s_static_dat_count; ++i)
    {
        if (!fade) raw_in_s[i]=raw[i]-nave;
        else
        {
            if (i>smpl) raw_in_s[i]=raw[i]-nave;
            else
            {
                raw_in_s[i]=int((double)(raw[i]-nave)*kv_smpl);
                kv_smpl += st_smpl; 
            }
        }
    }
    //qDebug()<<"DECODE -------"<<STATIC_DAT_COUNT<<">"<<s_static_dat_count<<raw_in_s[12000*120];
    /*int nave=int((double)sum/(double)s_static_dat_count);
    for (int i = 0; i<s_static_dat_count; ++i)
    {
        if (i>13*DEC_SAMPLE_RATE) raw_in_s[i]=0;
    }*/

    if (s_mode != 0 && s_mode != 12 && s_mode != 11 && s_mode != 13 && s_mode != 18 && !allq65)//old modes only kogato e celia region ili >14s
    {
        if (s_static_dat_count>14*DEC_SAMPLE_RATE) dtrim(raw_in_s,s_static_dat_count);
    }

    sum=0.0; //double mmm=0.0;
    for (int i = 0; i<s_static_dat_count; ++i)
    {
    	//if (raw_in_s[i] > sum1) sum1=raw_in_s[i];
        static_dat0[i]=(double)raw_in_s[i]*0.000390625;//2.70 =0.000390625 from 24-bit, old=0.1//28-bit=0.0000244140625 
        sum=sum+static_dat0[i]; //if (mmm<static_dat0[i]) mmm=static_dat0[i];
    }//qDebug()<<"new="<<QString("%1").arg(mmm,0,'f',12);
	//qDebug()<<1.76+(6.02*24bit);//SNR
    double ave=(double)sum/(double)s_static_dat_count;
    for (int j = 0; j<s_static_dat_count; ++j)
    {
        static_dat0[j]=(static_dat0[j]-ave);
    }

    if (s_static_dat_count<static_dat_max)
    {
        for (int j = s_static_dat_count; j<static_dat_max; ++j) static_dat0[j]=0.00000001;//2.70
        //qDebug()<<"flush0="<<static_dat_max - s_static_dat_count<<static_dat_max;
    }
	//if (id3decFt==1) qDebug()<<id3decFt<<count_q;
    bool nagain = false;//mousebutton Left=1, Right=3 fullfile=0 rtd=2
    if (s_mousebutton==3) nagain = true;

    double thrsum = 0.0;
    int nthr = s_thr_used;
    if ((s_mode!=11 && s_mode!=13 && s_mode!=18) || nagain || f_dec_sfox) nthr = 1;//2.76sh f_dec_sfox
    else if (nthr>1)
    {
        double limit = 300.0;//ft8 300
        if (s_mode==13) limit = 400.0;//ft4 500
        if (s_mode==18) limit = 500.0;//ft2 500
        double band_all = s_f01 - s_f00;

        thrsum = band_all/(double)nthr;
        if (nthr==6 && thrsum<limit) nthr--;
        thrsum = band_all/(double)nthr;
        if (nthr==5 && thrsum<limit) nthr--;
        thrsum = band_all/(double)nthr;
        if (nthr==4 && thrsum<limit) nthr--;
        thrsum = band_all/(double)nthr;
        if (nthr==3 && thrsum<limit) nthr--;
        thrsum = band_all/(double)nthr;
        if (nthr==2 && thrsum<limit) nthr--;
    }
    //if (nthr==1) qDebug()<<"Used Thread= 1"<<"-> THD BW= All";
    //else qDebug()<<"Used Thread="<<nthr<<"-> THD BW="<<thrsum;

    //int poly;
    //pthread_attr_t thread_attr;
    //struct sched_param param;
    //pthread_getschedparam(th,&poly,&param);
    //qDebug()<<param.sched_priority<<poly;
    /*pthread_attr_init(&thread_attr);  // Initialise the attributes
    pthread_attr_setschedpolicy(&thread_attr, SCHED_RR);  // Set attributes to FIFO RR policy    
    param.sched_priority = 0;
    pthread_attr_setschedparam(&thread_attr, &param); // Set attributes to priority 30*/
    /*pthread_create(&thread1, &thread_attr, KBD_thr, NULL);     // low priority: keyboard monitor
    param.sched_priority = 50;
    pthread_attr_setschedparam(&thread_attr, &param); // Set attributes to priority 50 (policy is already RR)
    pthread_create(&thread2, &thread_attr, UART_thr, NULL);    // medium  priority: UART
    pthread_attr_destroy(&thread_attr); // We've done with the attributes*/
    /*printf("Valid priority range for SCHED_OTHER: %d | %d\n",sched_get_priority_min(SCHED_OTHER),sched_get_priority_max(SCHED_OTHER));
    printf("Valid priority range for SCHED_FIFO: %d | %d\n",sched_get_priority_min(SCHED_FIFO),sched_get_priority_max(SCHED_FIFO));
    printf("Valid priority range for SCHED_RR: %d | %d\n",sched_get_priority_min(SCHED_RR),sched_get_priority_max(SCHED_RR));*/             
    if (nthr==1)
    {
        have_dec0_ = false;
        //2.56 stop thr_only_one_color = true;
        //s_f00=2000;
        //s_f01=2600;
        int const err = nbmStartThread(&th,DecoderMs::ThreadDecode); // voce 551: contato
        if (err != 0) nbmPeriodSkipped(err); // senza, il motore restava occupato per sempre
        //pthread_attr_destroy(&thread_attr);
    }
    else
    {
        //in= 2,3,4,5,6
        _f00_ = s_f00;
        //2.56 stop thr_only_one_color = true;
        double tcorf = 0.0;
        double corf = 25.0;
        int c_arrrs = 184000;//2.71 186000 ft8  15,5s
        if (s_mode==13)
        {
            corf = 50.0; //140
            c_arrrs = 96000;//ft4 8s
        }
        if (s_mode==18)
        {
            corf = 100.0; //140
            c_arrrs = 48000;//ft2 4s
        }

        // voce 809: solo le copie che servono; restano per i periodi dopo
        size_t const cdat = 190000;
        if (static_dat1.empty()) static_dat1.resize(cdat);
        if (nthr>2 && static_dat2.empty()) static_dat2.resize(cdat);
        if (nthr>3 && static_dat3.empty()) static_dat3.resize(cdat);
        if (nthr>4 && static_dat4.empty()) static_dat4.resize(cdat);
        if (nthr>5 && static_dat5.empty()) static_dat5.resize(cdat);
        for (int i = 0; i < c_arrrs; ++i)
        {
            //min=2
            static_dat1[i]=static_dat0[i];
            if (nthr>2) static_dat2[i]=static_dat0[i];
            if (nthr>3) static_dat3[i]=static_dat0[i];
            if (nthr>4) static_dat4[i]=static_dat0[i];
            if (nthr>5) static_dat5[i]=static_dat0[i];
        }
        //qDebug()<<"RXF---->"<<s_nfqso_all;
        _f01_ = _f00_ + thrsum;
        if (fabs(s_nfqso_all - _f01_)<11.0) tcorf = corf;
        _f01_ -= tcorf;
        have_dec0_ = false;
        end_dec0_ = false;
        //qDebug()<<"D1="<<_f00_<<_f01_<<_f01_-_f00_;
        _f02_ = _f01_ + thrsum + tcorf;
        if (fabs(s_nfqso_all - _f02_)<11.0) tcorf = corf;
        else tcorf = 0.0;
        _f02_ -= tcorf;
        have_dec1_ = false;
        end_dec1_ = false;
        //qDebug()<<"D2="<<_f01_<<_f02_<<_f02_-_f01_;
        if (nthr>2)
        {
            _f03_ = _f02_ + thrsum + tcorf;
            if (fabs(s_nfqso_all - _f03_)<11.0) tcorf = corf;
            else tcorf = 0.0;
            _f03_ -= tcorf;
            have_dec2_ = false;
            end_dec2_ = false;
            //qDebug()<<"D3="<<_f02_<<_f03_<<_f03_-_f02_;
        }
        if (nthr>3)
        {
            _f04_ = _f03_ + thrsum + tcorf;
            if (fabs(s_nfqso_all - _f04_)<11.0) tcorf = corf;
            else tcorf = 0.0;
            _f04_ -= tcorf;
            have_dec3_ = false;
            end_dec3_ = false;
            //qDebug()<<"D4="<<_f03_<<_f04_<<_f04_-_f03_;
        }
        if (nthr>4)
        {
            _f05_ = _f04_ + thrsum + tcorf;
            if (fabs(s_nfqso_all - _f05_)<11.0) tcorf = corf;
            else tcorf = 0.0;
            _f05_ -= tcorf;
            have_dec4_ = false;
            end_dec4_ = false;
            //qDebug()<<"D5="<<_f04_<<_f05_<<_f05_-_f04_;
        }
        if (nthr>5)
        {
            _f06_ = _f05_ + thrsum + tcorf;
            have_dec5_ = false;
            end_dec5_ = false;
            //qDebug()<<"D6="<<_f05_<<_f06_<<_f06_-_f05_;
        }
        //2.41 important to be here for slow speed PCs
        // IC8TEM-Claude (20/12, voce 545, Mac di DV6YDG: «Thread stack size exceeded» 39 s dopo l'avvio): qui e nel
        // thread unico sopra c'era pthread_create(...,NULL,...), pila di serie, 512K su macOS: DecoderFt8 (fase tardiva
        // a fine periodo) tiene array grandi sulla pila e la sforava. mshv_pthread_create chiede 16 MB fuori da Windows,
        // come la pila che wsjtx ha gia' su Windows (-Wl,--stack); su Windows nulla cambia (lib/nbm_thread_stack.h).
        // voce 713: un thread che non nasce non deve far aspettare gli altri: la sua parte di banda si da' per finita
        int failed = 0;
        int err = 0;
        auto const start = [&](pthread_t *t, void *(*fn)(void *), bool &ended)
        {
            int const r = nbmStartThread(t,fn); // voce 551: contato
            if (r == 0) return;
            ended = true;
            err = r;
            ++failed;
        };
        start(&th0,DecoderMs::ThrDec0,end_dec0_);
        start(&th1,DecoderMs::ThrDec1,end_dec1_);
        if (nthr>2) start(&th2,DecoderMs::ThrDec2,end_dec2_);
        if (nthr>3) start(&th3,DecoderMs::ThrDec3,end_dec3_);
        if (nthr>4) start(&th4,DecoderMs::ThrDec4,end_dec4_);
        if (nthr>5) start(&th5,DecoderMs::ThrDec5,end_dec5_);
        if (failed==nthr) nbmPeriodSkipped(err);
        else if (failed>0 && nbm_log)
            nbm_log(QStringLiteral("MSHV: %1 thread di decodifica su %2 non partiti (errore %3), parte della banda saltata").arg(failed).arg(nthr).arg(err));
    }
}
