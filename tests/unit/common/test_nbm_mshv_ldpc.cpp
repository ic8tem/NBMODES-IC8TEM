// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (28/12, voce 809, IC8TEM: «prima di pubblicare effettua nuova ottimizzazione di cpu gpu ram»): LDPC (174,91) di
// MSHV. La OSD a bit impacchettati e la BP con le posizioni gia' calcolate devono dare le uscite di prima fino all'ultimo bit.
// La OSD si confronta con osd174_91_slow (il codice di prima, ancora nel programma), la BP con la copia qui sotto.
#include <QtTest>
#include <QElapsedTimer>
#include <cfloat>
#include <cmath>
#include <cstring>
#include <limits>
#include <memory>
#include <random>
#include <vector>
#include "HvDecoderMs/decoderpom.h"
#undef I
#define MN_NM_NRW_FT_174_91
#include "HvMsPlayer/libsound/HvGenFt8/bpdecode_ft8_174_91.h"

namespace
{
// ---- copia del codice di prima della voce 809 (decoderpom.cpp), senza i commenti
void bshift1(bool *a,int cou_a,int ish)
{
    bool *t = new bool[cou_a+100]; //garmi pri goliam count hv v1.43 correct ok
    for (int i=0; i< cou_a; i++) t[i]=a[i];
    if (ish>0)
    {
        for (int i = 0; i <  cou_a; i++)
        {
            if (i+ish<cou_a) a[i]=t[i+ish];
            else a[i]=t[i+ish-cou_a];
        }
    }
    if (ish<0)
    {
        for (int i = 0; i <  cou_a; i++)
        {
            if (i+ish<0) a[i]=t[i+ish+cou_a];
            else a[i]=t[i+ish];
        }
    }
    delete [] t;
}
void platanh(double x, double &y)
{
    double isign=+1.0;
    double z;
    z=x;
    if ( x < 0.0 )
    {
        isign=-1.0;
        z=fabs(x);
    }
    if ( z <= 0.664 )
    {
        y=x/0.83;
        return;
    }
    else if ( z <= 0.9217 )
    {
        y=isign*(z - 0.4064)/0.322;
        return;
    }
    else if ( z <= 0.9951 )
    {
        y=isign*(z - 0.8378)/0.0524;
        return;
    }
    else if ( z <= 0.9998 )
    {
        y=isign*(z - 0.9914)/0.0012;
        return;
    }
    else
    {
        y=isign*7.0;
        return;
    }
}
void get_crc14(bool *mc,int len,int &ncrc)
{
    bool r[15+5];
    const bool p[15]=
        {
            1,1,0,0,1,1,1,0,1,0,1,0,1,1,1
        }
        ;//=26455
    for (int i = 0; i<15; ++i)
        r[i]=mc[i]; //r=mc(1:15)

    for (int i = 0; i<len-14; ++i)	//(len-15)=81   (len-14)=82
    {//do i=0,len-15
        r[14]=mc[i+14];//r(15)=mc(i+15)
        bool r0 = r[0];  //qDebug()<<i+14;
        for (int j = 0; j<15; ++j)
            r[j]=fmod(r[j]+r0*p[j],2);//r=mod(r+r(1)*p,2)
        bshift1(r,15,1);//r=cshift(r,1)
    }
    ncrc = 0;
    for (int i = 0; i < 14; ++i)
    {
        ncrc <<= 1;
        ncrc |= r[i];
    }
}
void decodeBefore(PomFt &pom,double *llr,int maxosd,int norder,bool *apmask,bool *message91,bool *cw,int &nharderror,double &dmin)
{
    const int N=174;
    const int K=91;
    const int M=(N-K);
    double zsave_[4][N];
    double tov_[N][3];
    double toc_[M][7];
    double tanhtoc_[M][7];
    double zsum[N+5];
    double zn[N+5];
    const int ncw=3;
    bool m96[96+5];
    bool hdec[N+2];
    bool nxor[N+2];
    int synd[M+5];
    int nosd=0;
    if (maxosd>3) maxosd=3;
    if (maxosd==0)
    {
        nosd=1;
        for (int i = 0; i < N; ++i)
            zsave_[0][i]=llr[i];
    }
    else if (maxosd>0)
        nosd=maxosd;
    else if (maxosd<0)
        nosd=0;
    for (int i = 0; i<N; ++i)
    {
        zsum[i]=0.0;
        for (int j = 0; j<3; ++j)
            tov_[i][j]=0.0;
    }
    for (int j = 0; j<M; ++j)
    {
        for (int i = 0; i<(nrw_ft8_174_91[j]); ++i)
        {
            toc_[j][i]=llr[Nm_ft8_174_91_[j][i]-1];
        }
    }
    int ncnt=0;
    int nclast=0;
    for (int iter = 0; iter<=30; ++iter)
    {
        for (int i = 0; i< N; ++i)
        {
            if ( apmask[i] != 1 )
            {
                double sumt = 0.0;
                for (int x = 0; x < ncw; ++x)
                    sumt+=tov_[i][x];
                zn[i]=llr[i]+sumt;
            }
            else
                zn[i]=llr[i];
            if (zn[i]>0.0)
                cw[i]=1;
            else
                cw[i]=0;
            if (iter<maxosd)
                zsum[i]+=zn[i];
        }
        if (iter<maxosd)
        {
            for (int i = 0; i< N; ++i) zsave_[iter][i]=zsum[i];
        }
        int ncheck=0;
        for (int i = 0; i < M; ++i)
        {
            int sum = 0;
            for (int x = 0; x < nrw_ft8_174_91[i]; ++x)
                sum += (int)cw[Nm_ft8_174_91_[i][x]-1];
            synd[i]= sum;
            if ( synd[i] & 1 ) ncheck++;
        }
        if ( ncheck == 0 )
        {
            int nbadcrc;
            for (int i = 0; i < 96; ++i)
            {
                m96[i]=0;
                if (i<77) m96[i]=cw[i];
                if (i>81) m96[i]=cw[i-5];
            }
            get_crc14(m96,96,nbadcrc);
            if (nbadcrc==0)
            {
                int count = 0;
                for (int i = 0; i < N; ++i)
                {
                    if ((double)(2*cw[i]-1)*llr[i] < 0.0 )
                        count++;
                }
                nharderror=count;
                for (int i = 0; i < 91; ++i)
                    message91[i]=cw[i];
                for (int i = 0; i < N; ++i)
                {
                    hdec[i]=0;
                    if (llr[i]>=0.0) hdec[i]=1;
                    nxor[i]=hdec[i] ^ cw[i];
                    dmin+=(double)nxor[i]*fabs(llr[i]);
                }
                return;
            }
        }
        if ( iter > 0 )
        {
            int nd=ncheck-nclast;
            if ( nd < 0 )
                ncnt=0;
            else
                ncnt++;
            if ( ncnt >= 5 && iter >= 10 && ncheck > 15)
            {
                nharderror=-1;
                break;
            }
        }
        nclast=ncheck;
        for (int j = 0; j < M; ++j)
        {
            for (int i = 0; i < nrw_ft8_174_91[j]; ++i)
            {
                int ibj=Nm_ft8_174_91_[j][i]-1;
                toc_[j][i]=zn[ibj];
                for (int kk = 0; kk < ncw; kk++)
                {
                    if ( Mn_ft8_174_91_[ibj][kk]-1 == j )
                        toc_[j][i]=toc_[j][i]-tov_[ibj][kk];
                }
            }
        }
        for (int i = 0; i < M; ++i)
        {
            for (int x = 0; x < nrw_ft8_174_91[i]; ++x)
                tanhtoc_[i][x]=tanh(-toc_[i][x]/2.0);
        }
        for (int j = 0; j < N; ++j)
        {
            for (int i = 0; i < ncw; ++i)
            {
                int ichk=Mn_ft8_174_91_[j][i]-1;
                double Tmn = 1.0;
                for (int z = 0; z < nrw_ft8_174_91[ichk]; ++z)
                {
                    if (Nm_ft8_174_91_[ichk][z]-1 != j)
                        Tmn = Tmn*tanhtoc_[ichk][z];
                }
                double y;
                platanh(-Tmn,y);
                tov_[j][i]=2.0*y;
            }
        }
    }
    for (int io = 0; io < nosd; ++io)
    {
        for (int j = 0; j < N; ++j)
            zn[j]=zsave_[io][j];
        double dminosd = 0.0;
        pom.osd174_91_slow(zn,apmask,norder,message91,cw,nharderror,dminosd);
        if (nharderror>0)
        {
            for (int i = 0; i < N; ++i)
            {
                hdec[i]=0;
                if (llr[i]>=0.0) hdec[i]=1;
                nxor[i]=hdec[i] ^ cw[i];
                dmin+=(double)nxor[i]*fabs(llr[i]);
            }
            return;
        }
    }
    nharderror=-1;
}

// ---- fine della copia

  struct Case {double llr[174]; bool ap[174]; int kind;};

  // parola di codice vera (messaggio a caso col suo CRC), rumore di forza varia, valori uguali, zeri, bit noti a priori
  class Maker
  {
  public:
    explicit Maker (unsigned seed) : rng_ {seed} {}
    Case next ()
    {
      Case c;
      bool m96[96] {}, cw[174] {};
      for (int i = 0; i < 77; ++i) m96[i] = rng_ () & 1;
      int crc;
      get_crc14 (m96, 96, crc);
      for (int i = 0; i < 77; ++i) cw[i] = m96[i];
      for (int i = 0; i < 14; ++i) cw[77 + i] = (crc >> (13 - i)) & 1;
      parity (cw);
      static double const sigmas[] {1.5, 2.5, 3.5, 4.5, 5.5, 7.0, 1000.0};
      double const sigma = sigmas[rng_ () % 7];
      std::normal_distribution<double> g;
      for (int i = 0; i < 174; ++i)
        c.llr[i] = sigma > 100 ? 4.0 * g (rng_) : 6.0 * (cw[i] ? 1 : -1) + sigma * g (rng_);
      std::memset (c.ap, 0, sizeof c.ap);
      c.kind = rng_ () % 8;
      switch (c.kind)
        {
        case 0: for (auto& x : c.llr) x = std::nearbyint (x / 2.0); break;                  // molte parita'
        case 1: for (auto& x : c.llr) x = x >= 0 ? 1.0 : -1.0; break;                       // solo decisioni secche
        case 2: for (int i = 0; i < 174; i += 9) c.llr[i] = i % 2 ? 0.0 : -0.0; break;
        case 3: apriori (c, cw, 0, 77, 1.01 * top (c)); break;
        case 4: apriori (c, cw, 0, 29, 1.01 * top (c)); apriori (c, cw, 74, 77, 1.01 * top (c)); break;
        case 5: for (int i = 0; i < 174; ++i) if (rng_ () % 9 == 0) apriori (c, cw, i, i + 1, 3.0); break;
        default: break;
        }
      return c;
    }

    // le colonne senza il bit b del messaggio sono le piu' forti: fra le prime 111 un perno manca di sicuro
    Case noPivot (int b)
    {
      Case c = next ();
      std::memset (c.ap, 0, sizeof c.ap);
      c.kind = 100;
      bool cw[174] {};
      cw[b] = true;
      parity (cw);
      int strong = 0;
      for (int i = 0; i < 174; ++i) if (!cw[i]) {c.llr[i] += c.llr[i] >= 0 ? 1000.0 : -1000.0; ++strong;}
      if (strong < 111) c.kind = -1;
      return c;
    }

  private:
    static double top (Case const& c) {double t = 0; for (double x : c.llr) t = std::max (t, std::fabs (x)); return t;}
    static void apriori (Case& c, bool const * cw, int from, int to, double mag)
    {
      for (int i = from; i < to; ++i) {c.ap[i] = true; c.llr[i] = cw[i] ? mag : -mag;}
    }
    static void parity (bool * cw)
    {
      for (int i = 0; i < 83; ++i)
        {
          int n = 0;
          for (int j = 0; j < 91; ++j)
            n += cw[j] && ((QString (g_ft8_174_91[i][j / 4]).toInt (nullptr, 16) >> (3 - j % 4)) & 1);
          cw[91 + i] = n & 1;
        }
    }
    std::mt19937 rng_;
  };

  struct Out
  {
    bool message[120] {};
    bool cw[174] {};
    int hard = 0;
    double dmin = 0.0;
    bool operator== (Out const& o) const
    {
      return !std::memcmp (message, o.message, sizeof message) && !std::memcmp (cw, o.cw, sizeof cw) && hard == o.hard
        && !std::memcmp (&dmin, &o.dmin, sizeof dmin);
    }
  };
}

class TestNbmMshvLdpc : public QObject
{
  Q_OBJECT

private slots:
  void initTestCase ()
  {
    pom_.reset (new PomFt);
    pom_->initPomFt ();
  }

  void osdSameBits_data ()
  {
    QTest::addColumn<int> ("ndeep");
    QTest::addColumn<bool> ("var");
    QTest::newRow ("1") << 1 << false;
    QTest::newRow ("2") << 2 << false;
    QTest::newRow ("2 var") << 2 << true;
  }
  void osdSameBits ()
  {
    QFETCH (int, ndeep);
    QFETCH (bool, var);
    Maker mk {809u + ndeep};
    int good = 0;
    for (int n = 0; n < 4000; ++n)
      {
        Case c = mk.next ();
        Out a, b;
        pom_->osd174_91_slow (c.llr, c.ap, ndeep, a.message, a.cw, a.hard, a.dmin, var);
        pom_->osd174_91_1 (c.llr, c.ap, ndeep, b.message, b.cw, b.hard, b.dmin, var);
        QVERIFY2 (a == b, qPrintable (QString {"caso %1, tipo %2: %3/%4, %5/%6"}.arg (n).arg (c.kind).arg (a.hard).arg (b.hard).arg (a.dmin, 0, 'g', 17).arg (b.dmin, 0, 'g', 17)));
        good += a.hard > 0;
      }
    qInfo ("%d letti su 4000", good);
    QVERIFY (good > 500 && good < 3900);   // la prova vale solo se ci sono sia letture buone sia fallite
  }

  void missingPivot ()
  {
    Maker mk {91u};
    int used = 0;
    for (int n = 0; n < 1820; ++n)
      {
        Case c = mk.noPivot (n % 91);
        if (c.kind < 0) continue;
        ++used;
        Out a, b;
        pom_->osd174_91_slow (c.llr, c.ap, 2, a.message, a.cw, a.hard, a.dmin);
        pom_->osd174_91_1 (c.llr, c.ap, 2, b.message, b.cw, b.hard, b.dmin);
        QVERIFY2 (a == b, qPrintable (QString {"caso %1: %2/%3"}.arg (n).arg (a.hard).arg (b.hard)));
      }
    qInfo ("%d casi", used);
    QVERIFY (used > 500);
  }

  void notFinite ()
  {
    Maker mk {1u};
    for (double bad : {std::numeric_limits<double>::infinity (), std::numeric_limits<double>::quiet_NaN ()})
      {
        Case c = mk.next ();
        c.llr[17] = bad;
        Out a, b;
        pom_->osd174_91_slow (c.llr, c.ap, 2, a.message, a.cw, a.hard, a.dmin);
        pom_->osd174_91_1 (c.llr, c.ap, 2, b.message, b.cw, b.hard, b.dmin);
        QVERIFY (a == b);
      }
  }

  void bpSameBits_data ()
  {
    QTest::addColumn<int> ("maxosd");
    for (int m : {-1, 0, 2, 3}) QTest::newRow (qPrintable (QString::number (m))) << m;
  }
  void bpSameBits ()
  {
    QFETCH (int, maxosd);
    Maker mk {77u + maxosd};
    int good = 0, failed = 0;
    for (int n = 0; n < 1500; ++n)
      {
        Case c = mk.next ();
        Out a, b;
        decodeBefore (*pom_, c.llr, maxosd, 2, c.ap, a.message, a.cw, a.hard, a.dmin);
        pom_->decode174_91 (c.llr, maxosd, 2, c.ap, b.message, b.cw, b.hard, b.dmin);
        QVERIFY2 (a == b, qPrintable (QString {"caso %1, tipo %2: %3/%4"}.arg (n).arg (c.kind).arg (a.hard).arg (b.hard)));
        (a.hard >= 0 ? good : failed)++;
      }
    qInfo ("%d letti, %d no", good, failed);
    QVERIFY (good > 100 && failed > 100);
  }

  // Tempi, solo a mano (NBM_LDPC_TEMPI=1): il PC deve essere libero
  void timing ()
  {
    if (!qEnvironmentVariableIsSet ("NBM_LDPC_TEMPI")) QSKIP ("NBM_LDPC_TEMPI non impostata");
    Maker mk {5u};
    std::vector<Case> cases;
    for (int n = 0; n < 1000; ++n) cases.push_back (mk.next ());
    for (int round = 0; round < 5; ++round)
      {
        QElapsedTimer t;
        t.start ();
        for (auto& c : cases) {Out a; decodeBefore (*pom_, c.llr, 2, 2, c.ap, a.message, a.cw, a.hard, a.dmin);}
        double const before = t.nsecsElapsed () / 1e6;
        t.restart ();
        for (auto& c : cases) {Out a; pom_->decode174_91 (c.llr, 2, 2, c.ap, a.message, a.cw, a.hard, a.dmin);}
        qInfo ("BP e OSD, 1000 casi: prima %.1f ms, dopo %.1f ms", before, t.nsecsElapsed () / 1e6);
      }
  }

private:
  std::unique_ptr<PomFt> pom_;
};

QTEST_GUILESS_MAIN (TestNbmMshvLdpc)
#include "test_nbm_mshv_ldpc.moc"
