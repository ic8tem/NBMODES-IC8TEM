// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM (D5): generatori TX dei modi MS di MSHV (FSK441, FSK315, JTMS, ISCAT-A/B, JT6M)
// tolti dalla classe GenMessage di MSHV (LZ2HV, GPL v3, genmesage_ms.cpp) senza la parte audio.
// Generano a 44100 Hz come MSHV; nbm_ms_txgen_48k () ricampiona a 48000 Hz per il modulatore.
#include <math.h>
#include <string.h>
#include <ctype.h>
#include <vector>
#include <QString>
#include "HvMsPlayer/libsound/HvGenMsk/genmesage_msk.h"
#define _FSK441_DH_
#define _JTMS_DH_
#define _ISCAT_DH_
#include "config_msg_all.h"
#include "nbm_ms_txgen.hpp"

class MsTxGen
{
public:
  MsTxGen () : wave (44100 * 32, 0) {iwave = wave.data ();}
  int abc441 (char * msg, int count_msg);
  int genms (char * msg28, double samfac, int isrch);
  int gentone (double * x, int n, int k, double samfac);
  int gen6m (char * msg, double samfac);
  int geniscat (char * msg, int nmsg, int mode4, double samfac);
  int fsk (char * msg, int nmsg, int mod_ident);
  double GEN_SAMPLE_RATE {44100.0};
  double koef_srate {4.0};
  double twopi {8.0 * atan (1.0)};
  short itone_s[4096];
  std::vector<int> wave;
  int * iwave;
};

int MsTxGen::abc441(char*msg,int count_msg)
{
    int count;// = 3*count_msg;
    // samo golemi bukwi HV

    for (int i = 0; i < count_msg; i++)
    {
        int j;
        j = (int)msg[i];
        //c++   ==.EQ. !=.NE. >.GT. <.LT. >=.GE. <=.LE.
        if (j<0 || j>91)
            j=32;
        int n;
        n = lookup_FSK441_TXRX[j];
        itone_s[3*(i+1)-3]=n/16 + 1;
        itone_s[3*(i+1)-2]=fmod(n/4,4) + 1;
        itone_s[3*(i+1)-1]=fmod(n,4) + 1;
        //qDebug()<<j<<n;
    }
    //qDebug()<<"itone1_441"<<3*(count_msg+1)-1;
    count=3*count_msg;
    return count;
}
int MsTxGen::genms(char*msg28,double samfac,int isrch)
{
    int k = 0;
    // hv v1.01 29 to 59
    char msg[59+1] = {' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',
                      ' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',
                      ' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',
                      ' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',
                      ' ',' '};
    /// //  2 2 2  2  4  2  4  6
    //data np/5,7,9,11,13,17,19,23,29/  !Permissible message lengths
    int np[13] ={5,7,9,11,13,17,19,23,29,31,33,35,37};// hv v.1.01 {5,7,9,11,13,17,19,23,29} to {5,7,9,11,13,17,19,23,29,31,33,35,37,39}
    int sent[203*2];

	//!                    1         2         3         4         5         6
	//!          0123456789012345678901234567890123456789012345678901234567890123
	//  data cc/'0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ./?-                 _     @'/

    double dt,phi,f,f0,dfgen,dphi,foffset;
    int NMAX=30*GEN_SAMPLE_RATE;

    //qDebug()<<"strlen(msg)";
    for (int z = 0; z < 58; z++)// hv v1.01 28 to 58
    {
        msg[z] = msg28[z];//Extend to 29 characters
    }

    int i =0;
    for (i = 58; i >= 0; i--)// hv v1.01 28 to 58
    {
        if (msg[i]!=' ')
            break;
    }
    int iz=i+2;  //hv ok +1 interval nakraia !Add one for space at EOM
    int msglen=iz;
    //qDebug()<<msg<<msglen;

    if (isrch!=0) goto c3;//hv ????
//c++   ==.EQ. !=.NE. >.GT. <.LT. >=.GE. <=.LE.
    for (i = 0; i < 13; i++)//hv v.1.01 9 to 23
    {
        if (np[i]>=iz) goto c2;
    }
    i=7;//f90 = 8 c++ = 7
c2:
    msglen=np[i];//???hv
    //qDebug()<<msglen<<i<<iz;

//! Convert message to a bit sequence, 7 bits per character (6 + even parity)
c3: // sent=0;
    k=0;
    for (int j = 0; j < msglen; j++)
    {
        if (msg[j]==' ')
        {
            i=57;//v negovata 58 no go vra6ta -1 posle
            goto c5;
        }
        else
        {
            for (i = 0; i < 64; i++)
            {
                if (msg[j]==cc_JTMS_TX[i])
                {
                    //qDebug()<<msg[j];
                    goto c5;
                }
            }
        }

c5:
        //qDebug()<<i;
        /*
        AND 	IAND 	IAND(N,M) 	& 	n&m 	.
        OR 	IOR 	IOR(N,M) 	| 	n|m 	.
        Exclusive OR 	IEOR 	IEOR(N,M) 	^ 	n^m 	.
        1's Complement 	INOT 	INOT(N) 	~ 	~n 	.
        Left Shift 	ISHFT 	ISHFT(N,M) (M > 0) 	<< 	n<<m 	n shifted left by m bits
        Right Shift 	ISHFT 	ISHFT(N,M) (M < 0) 	>> 	n>>m 	n shifted right by m bits
        */

        int m=0;
        for (int n = 5; n >= 0; n--)
        {
            sent[k]=1 & (i >> n);//sent(k)=iand(1,ishft(i-1,-n))
            m=m+sent[k];
            //qDebug()<<sent[k]<<i<<n<<k;
            k++;
        }

        sent[k]=m & 1;  //sent(k)=iand(m,1)                   //!Insert parity bit
        //qDebug()<<sent[k]<<"parity"<<k;
        k++;
    }
    int nsym=k;
    //qDebug()<<k;

	//! Set up necessary constants
    int nsps=8*koef_srate; //111 to4no 4islo
    dt=1.0/(samfac*GEN_SAMPLE_RATE);
    f0=(double)GEN_SAMPLE_RATE/nsps;  //qDebug()<<f0;                             // 1575.0 Hz
    dfgen=0.5*f0;       //qDebug()<<dfgen;                          //  787.5 Hz
    foffset=1500.0 - f0;
    k=0;
    phi=0.0;
    int nrpt=(double)NMAX/(nsym*nsps); //qDebug()<<"1"<<nrpt;
    //nrpt=(double)NMAX/((double)nsym*(8.0*koef_11025));//qDebug()<<"2"<<nrpt;
    if (isrch!=0) nrpt=1;

    for (int irpt = 0; irpt < nrpt; irpt++)
    {
        for (int j = 0; j < nsym; j++)
        {
            if (sent[j]==1)
                f=f0 + 0.5*dfgen + foffset;
            else
                f=f0 - 0.5*dfgen + foffset;

            dphi=twopi*f*dt;

            for (i = 0; i < nsps; i++)
            {
                phi=phi+dphi;
                if (isrch==0)
                {
                    iwave[k]=(int)(8380000.0*sin(phi));//2.70 8380000.0 full=8388607
                }
                //else
                //cwave[k]=cmplx(cos(phi),sin(phi))
                //cwave[k]=cos(phi)+sin(phi)*I;
                k++;
            }
        }
    }

    if (isrch==0)
    {        
        for (i = 0; i < 5; ++i) iwave[k+i]=0; //iwave(k+1:)=0
    }

    //qDebug()<<k;
    return k;
}
///////////// JT6M /////////////////////////////////////
int MsTxGen::gentone(double *x,int n,int k,double samfac)
{
    //real*4 x(512)
    double dt,f;
    int kk = 0;
    dt=1.0/(samfac*GEN_SAMPLE_RATE);
    f=(double)(n+51)*GEN_SAMPLE_RATE/(512.0*koef_srate);//111
    //qDebug()<<samfac;
    //do i=1,512
    for (int i = 0; i < 512*koef_srate; i++)
        x[i+k]=sin(twopi*i*dt*f);

    kk=k+512*koef_srate;

    return kk;
}
int MsTxGen::gen6m(char *msg,double samfac)
{
    //! Encodes a message into a wavefile for transmitting JT6M signals.
    //const int NMAX=44544*koef_srate;  //hv v1.01 //!NMAX=28*512*3/2: hv v1.01 !NMAX=58*512*3/2: number of waveform samples
    double x[178180]; //178176             //!Data for wavefile
    int imsg[58+1];    //hv v1.01
    int nwave = 0;

    int nmsg=0;
    int i;
    for (i = 58; i >= 0; i--)
    {
        if (msg[i]!=' ')
            break;
    }
    nmsg=i+2;
    int odd = (int)fmod(nmsg,2);
    // na ne4eten broi ima dva intervala fakt
    if (odd==1)
    {
        nmsg=nmsg+1;       //!Make it even 4eten
    }
    //qDebug()<<"len 4eten"<<nmsg;
    //qDebug()<<"msg="<<msg<<nmsg;
    nwave=(double)nmsg*512*koef_srate*3/2;
    for (int m = 0; m < nmsg; m++)                            //!Get character code numbers
    {
        int ic=m;
        int n=(int)msg[ic];
        //! Calculate i in range 0-42:
        //c++   ==.EQ. !=.NE. >.GT. <.LT. >=.GE. <=.LE.
        if (n>=(int)('0') && n<=(int)('9')) i=n-(int)('0');
        if (msg[ic]=='.') i=10;
        if (msg[ic]==',') i=11;
        if (msg[ic]==' ') i=12;
        if (msg[ic]=='/') i=13;
        if (msg[ic]=='#') i=14;
        if (msg[ic]=='?') i=15;
        if (msg[ic]=='$') i=16;
        if (n>=(int)('a') && n<=(int)('z')) i=n-(int)('a')+17;
        if (n>=(int)('A') && n<=(int)('Z')) i=n-(int)('A')+17;
        imsg[m]=i;
        //qDebug()<<"msg="<<msg[ic]<<"=end";
    }

    int k=0;
    //do i=1,nmsg,2
    for (i = 0; i < nmsg; i+=2)
    {
        k = gentone(x,-1,k,samfac);               //!Generate a sync tone
        k = gentone(x,imsg[i],k,samfac);          //!First character
        k = gentone(x,imsg[i+1],k,samfac);        //!Second character
    }

    //do i=1,nwave
    for (i = 0; i < nwave; i++)
        iwave[i]=(int)(8380000.0*x[i]);//2.70 8380000.0 full=8388607

    return nwave;
}
///////////// JT6M /////////////////////////////////////

int MsTxGen::geniscat(char *msg,int nmsg,int mode4,double samfac)
{
    //! Generate an ISCAT waveform.
    int nwave = 0;
    int NMAX=30*GEN_SAMPLE_RATE;
    //int NSZ=1291;
    //char msgsent[29];                    //!Message to be transmitted
    int imsg[61];//hv v1.01 31 to 61
    //char c[43];
    double dt,f0,df,pha;
    int icos[4] = {0,1,3,2};                                //!Costas array
    /*int nsync = 3;
    int nlen = 2;
    int ndat = 18;*/

    //data nsync/4/,nlen/2/,ndat/18/
    //data c/'0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ /.?@-'/

    double nsps=(double)512.0*koef_srate/mode4;//111
    df=(double)GEN_SAMPLE_RATE/nsps;
    dt=1.0/(samfac*GEN_SAMPLE_RATE);
    f0=47.0*df;
    if (mode4==2) f0=13*df;
    int nsym=NMAX/nsps;

    int nblk=nsync_tx+nlen_tx+ndat_tx;
    int msglen=nmsg+1;
    int k=0;
    //int kk=0;
    imsg[0]=40; //!Always start with BOM char: '@'
    
    
    for (int i = 0; i < nmsg; i++)
    {                                //!Define the tone sequence
        //imsg(i+1)=36
        imsg[i+1]=36;                             //!Illegal char set to blank
        for (int j = 0; j< 42; j++)
        {
            if (msg[i]==c_ISCAT_TX[j])
                //imsg(i+1)=j-1;
                imsg[i+1]=j;
        }
    }
    for (int i = 0; i < nsym; i++)
    {//do i=1,nsym                                 //!Total symbols in 30 s
        //j=mod(i-1,nblk)+1
        int j=fmod(i,nblk);//pri nsync =3 -> nblk+1 na dolu gi pazi >= i <=
        //c++   ==.EQ. !=.NE. >.GT. <.LT. >=.GE. <=.LE.
        //if(j.le.nsync) then
        if (j+1<=nsync_tx)
            itone_s[i]=icos[j];                      //!Insert 4x4 Costas array
        //else if(j.gt.nsync .and. j.le.nsync+nlen) then
        else if (j+1>nsync_tx && j+1<=nsync_tx+nlen_tx)
        {
            itone_s[i]=msglen;                       //!Insert message-length indicator
            //if(j.ge.nsync+2) then
            if (j+1>=nsync_tx+2)
            {
                //n=msglen + 5*(j-nsync-1)
                int n=msglen + 5*(j+1-nsync_tx-1);// 0 mai e 1
                if (n>41)
                    n=n-42;
                itone_s[i]=n;
            }
        }
        else
        {
            //k=k+1;
            //kk=mod(k-1,msglen)+1
            int kk=fmod(k,msglen);  //qDebug()<<"iskat"<<kk<<i;
            itone_s[i]=imsg[kk];
            k++;
        }
    } 

    k=0;
    pha=0.0;
    for (int m = 0; m < nsym; m++)
    {                                   //!Generate iwave
        double f=f0 + itone_s[m]*df;
        double dpha=twopi*f*dt;
        for (int i = 0; i < nsps; i++)
        {
            //k=k+1
            pha=pha+dpha;
            iwave[k]=(int)(8380000.0*sin(pha));//2.70 8380000.0 full=8388607
            k++;
        }
    }
    nwave=k;
    //qDebug()<<"nwave="<<nwave;
    //qDebug()<<"itone2_iskat"<<nsym;
    return nwave;
}

// parte FSK441/FSK315 di GenMessage::hvmsgen (MSHV)
int MsTxGen::fsk (char * msg, int nmsg, int mod_ident)
{
  double const dt = 1.0 / GEN_SAMPLE_RATE;
  int const NMSGMAX = 36;
  if (nmsg <= NMSGMAX) nmsg = nmsg + 1;
  int const ndits = abc441 (msg, nmsg);
  int const nspd = NSPD_FOM_MODE (mod_ident) * koef_srate;
  int const LTone = LTONE_FOM_MODE (mod_ident);
  double const df = GEN_SAMPLE_RATE / nspd;
  double pha = 0.0;
  int k = 0;
  int const nrpt = 30.0 * GEN_SAMPLE_RATE / double (nspd * ndits);
  for (int irpt = 0; irpt < nrpt; irpt++)
    for (int m = 0; m < ndits; m++)
      {
        double const freq = (LTone - 1 + itone_s[m]) * df;
        double const dpha = twopi * freq * dt;
        for (int i = 0; i < nspd; i++)
          {
            pha = pha + dpha;
            iwave[k++] = int (8380000.0 * sin (pha));
          }
      }
  return k;
}

int nbm_ms_txgen (char const * message, int modeId, std::vector<float> & out44100)
{
  MsTxGen g;
  // come hvmsgen: messaggio in maiuscolo, spazi in coda, lunghezza fino all'ultimo carattere
  char msg[430];
  memset (msg, ' ', sizeof msg);
  int const n0 = int (strlen (message));
  for (int i = 0; i < n0 && i < 420; ++i) msg[i] = char (toupper (message[i]));
  int x;
  for (x = 36; x >= 0; x--) if (msg[x] != ' ') break;
  int const nmsg = x + 1;
  int nwave = 0;
  switch (modeId)
    {
    case 1: nwave = g.genms (msg, 1.0, 0); break;                 // JTMS
    case 2: case 3: nwave = g.fsk (msg, nmsg, modeId); break;     // FSK441, FSK315
    case 4: nwave = g.geniscat (msg, nmsg, 1, 1.0); break;        // ISCAT-A
    case 5: nwave = g.geniscat (msg, nmsg, 2, 1.0); break;        // ISCAT-B
    case 6: nwave = g.gen6m (msg, 1.0); break;                    // JT6M
    default: return 0;
    }
  if (nwave <= 0) return 0;
  // JT6M (e ogni onda piu' corta) viene ripetuta come fa il player di MSHV, fino a 30 s
  int const total = nwave < 30 * 44100 ? 30 * 44100 : nwave;
  out44100.resize (total);
  for (int i = 0; i < total; ++i) out44100[i] = float (g.iwave[i % nwave] / 8388607.0);
  return total;
}

int nbm_ms_txgen_48k (char const * message, int modeId, std::vector<float> & out48000)
{
  if (modeId == 12)
    {
      // MSKMS (MSK144 con i rapporti in dB dei modi MS, MSHV): genmsk lavora gia' a 12000*4 = 48000 Hz
      char msg[430];
      memset (msg, ' ', sizeof msg);
      int const n0 = int (strlen (message));
      for (int i = 0; i < n0 && i < 420; ++i) msg[i] = char (toupper (message[i]));
      msg[37] = 0;
      std::vector<int> w (48000);
      int i4tone[234] {};
      GenMsk gen {false};
      int const n = gen.genmsk (msg, 1.0, i4tone, true, w.data (), 48000.0, 4.0, 0, 12, true);
      if (n <= 0) return 0;
      out48000.resize (30 * 48000);
      for (int i = 0; i < 30 * 48000; ++i) out48000[i] = float (w[i % n] / 8388607.0);
      return 30 * 48000;
    }
  std::vector<float> a;
  int const n = nbm_ms_txgen (message, modeId, a);
  if (n <= 0) return 0;
  // 44100 -> 48000 con sinc finestrato (taglio 20 kHz)
  double const ratio = 44100.0 / 48000.0, fc = 20000.0 / 44100.0;
  int const m = int (n / ratio), half = 16;
  out48000.assign (m, 0.f);
  for (int k = 0; k < m; ++k)
    {
      double const t = k * ratio;
      int const c = int (t);
      double s = 0, w = 0;
      for (int i = c - half + 1; i <= c + half; ++i)
        {
          if (i < 0 || i >= n) continue;
          double const d = t - i;
          double const sinc = fabs (d) < 1e-9 ? 2 * fc : sin (2 * M_PI * fc * d) / (M_PI * d);
          double const win = 0.5 + 0.5 * cos (M_PI * d / half);
          s += a[i] * sinc * win;
          w += sinc * win;
        }
      out48000[k] = float (w != 0 ? s / w : 0);
    }
  return m;
}
