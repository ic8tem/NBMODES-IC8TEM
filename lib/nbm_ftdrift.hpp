/* NBMODES-IC8TEM (D2): FT8 / FT4 drift recovery, from MSHV-IC8TEM-2 (IC8TEM mod)
 *
 * Recovers FT8/FT4 signals with a LINEAR frequency drift (unstable VHF/UHF/SHF
 * oscillators, Doppler from aircraft or satellites, transverters warming up),
 * the way MadModem combines it:
 *
 *  1. TRACKING   - the drift rate measured on the DX station in a previous
 *                  period moves the search centre where the signal should be
 *                  now (marker + rate * elapsed time, at most 60 s old).
 *  2. SEARCH     - in a 1 kHz complex baseband around the RX marker the sync
 *                  symbols alone (FT8 Costas 3x7, FT4 4x4) are scored for every
 *                  start time, centre frequency and drift rate; at most 12
 *                  hypotheses are kept.
 *  3. DECHIRP    - the analytic copy of the audio is multiplied by a quadratic
 *                  phase that removes the linear drift exactly, also inside
 *                  each symbol, keeping the protocol tone spacing.
 *  4. VALIDATION - the corrected audio goes to the normal MSHV decoder
 *                  (LDPC + CRC + message checks): the drift fit never replaces
 *                  FEC and never overrides a decode already printed.
 *
 * It runs only when enabled (Decode menu), only on 144 MHz and above, only
 * after every normal pass and only when the DX call (or, without a DX call,
 * a signal near the RX marker) was not decoded normally.
 *
 * Algorithm and parameters from MadModem by Lucian-Ioan Papadopol, IZ6NNH
 * (https://github.com/l-papadopol/MM, GPLv3): modems/ft8/Ft8RxDecoder.cpp
 * recoverDriftingSignal(), dsp/gpu/FtSyncCompute.cpp cpuTiming(),
 * makeWindowedSincLowpass(), extractComplexBaseband(). Thanks to IZ6NNH for
 * sharing the ideas. This is a plain C++ (CPU only) re-implementation for MSHV.
 *
 * May be used under the terms of the GNU General Public License v3 or later.
 */
#ifndef NBM_FTDRIFT_HPP
#define NBM_FTDRIFT_HPP

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <complex>
#include <cstdlib>
#include <mutex>
#include <string>
#include <vector>

namespace HvFtDrift
{
typedef std::complex<double> cplx;
static const double kTwoPi = 6.283185307179586476925286766559;

/* ---------------- settings (set from the GUI, read by the decoders) ---------------- */
inline std::atomic<bool> &EnabledRef()
{
    static std::atomic<bool> v(false);
    return v;
}
inline std::atomic<double> &MaxRateRef()// Hz per second
{
    static std::atomic<double> v(2.0);
    return v;
}
inline std::atomic<long long> &RadioHzRef()
{
    static std::atomic<long long> v(0);
    return v;
}
inline void SetEnabled(bool f)
{
    EnabledRef().store(f);
}
inline void SetMaxRate(double r)
{
    MaxRateRef().store(std::max(0.25,std::min(20.0,r)));
}
inline void SetRadioHz(long long hz)
{
    RadioHzRef().store(hz);
}
inline bool Active()// enabled and on 144 MHz or above
{
    return EnabledRef().load() && RadioHzRef().load() >= 144000000LL;
}

/* ---------------- tracking of the DX station drift ---------------- */
struct Track
{
    int slotSec = -1;     // second of the day of the period start
    double freqHz = 0.0;  // frequency decoded then
    double rate = 0.0;    // drift rate measured then (Hz/s)
    double markerHz = 0.0;// RX marker then
    long long radioHz = 0;
    std::string call;
};
inline std::mutex &TrackMutex()
{
    static std::mutex m;
    return m;
}
inline Track &TrackFor(bool ft4)
{
    static Track t[2];
    return t[ft4 ? 1 : 0];
}
// seconds of the day from "hhmmss" (MSHV period time)
inline int SecOfDay(const std::string &hhmmss)
{
    if (hhmmss.size() < 6) return -1;
    int h = std::atoi(hhmmss.substr(0,2).c_str());
    int m = std::atoi(hhmmss.substr(2,2).c_str());
    int s = std::atoi(hhmmss.substr(4,2).c_str());
    return h*3600+m*60+s;
}
inline int ElapsedSec(int from,int to)
{
    if (from < 0 || to < 0) return -1;
    int d = to-from;
    if (d < 0) d += 86400;// midnight
    return d;
}
// Search centre: the RX marker, or where the tracked DX station should be now.
inline double SearchCentre(bool ft4,const std::string &dxCall,double rxMarker,int slotSec,bool &tracking)
{
    std::lock_guard<std::mutex> lock(TrackMutex());
    const Track &t = TrackFor(ft4);
    const long long radio = RadioHzRef().load();
    const int el = ElapsedSec(t.slotSec,slotSec);
    tracking = t.slotSec >= 0 && !dxCall.empty() && t.call == dxCall &&
               std::llabs(radio-t.radioHz) < 1000 && el >= 0 && el <= 60 &&
               (std::fabs(rxMarker-t.markerHz) <= 3.0 || std::fabs(rxMarker-t.freqHz) <= 3.0);
    if (!tracking) return rxMarker;
    return std::max(100.0,std::min(3000.0,t.freqHz + t.rate*(double)el));
}
// The DX station was decoded normally: keep the track position, rate unchanged.
inline void NoteNormalDecode(bool ft4,const std::string &dxCall,double freqHz,double rxMarker,int slotSec)
{
    std::lock_guard<std::mutex> lock(TrackMutex());
    Track &t = TrackFor(ft4);
    if (t.call != dxCall || t.slotSec < 0) return;
    t.slotSec = slotSec;
    t.freqHz = freqHz;
    t.markerHz = rxMarker;
}
// The DX station was recovered with a drift rate: start/refresh the track.
inline void NoteDriftDecode(bool ft4,const std::string &dxCall,double freqHz,double rate,double rxMarker,int slotSec)
{
    std::lock_guard<std::mutex> lock(TrackMutex());
    Track &t = TrackFor(ft4);
    t.slotSec = slotSec;
    t.freqHz = freqHz;
    t.rate = rate;
    t.markerHz = rxMarker;
    t.radioHz = RadioHzRef().load();
    t.call = dxCall;
}

// Only one decoder thread runs the recovery for a period (the FT8/FT4 decoders run
// in parallel on adjacent audio ranges and two of them may hold the RX frequency).
inline bool ClaimPeriod(bool ft4,int slotSec)
{
    static int claimed[2] = {-2,-2};
    std::lock_guard<std::mutex> lock(TrackMutex());
    int &c = claimed[ft4 ? 1 : 0];
    if (c == slotSec) return false;
    c = slotSec;
    return true;
}

/* ---------------- DSP helpers (from MadModem, GPLv3) ---------------- */
inline std::vector<double> WindowedSincLowpass(int tapCount,double cutoffHz,double sampleRate)
{
    if ((tapCount & 1) == 0) ++tapCount;
    tapCount = std::max(9,tapCount);
    const int half = tapCount/2;
    const double fc = std::max(1.0,std::min(cutoffHz,sampleRate*0.49))/sampleRate;
    std::vector<double> taps((size_t)tapCount,0.0);
    double sum = 0.0;
    for (int i = -half; i <= half; ++i)
    {
        const double sinc = (i == 0) ? (2.0*fc) : (std::sin(kTwoPi*fc*(double)i)/((kTwoPi*0.5)*(double)i));
        const double w = 0.54+0.46*std::cos((kTwoPi*0.5)*(double)i/(double)(half+1));
        taps[(size_t)(i+half)] = sinc*w;
        sum += sinc*w;
    }
    if (std::fabs(sum) < 1.0e-12) sum = 1.0;
    for (size_t i = 0; i < taps.size(); ++i) taps[i] /= sum;
    return taps;
}
// Mix to baseband around mixHz, low-pass, decimate (12 kHz real input).
inline bool ComplexBaseband(const double *x,int n,int outputCount,int decimation,double mixHz,
                            const std::vector<double> &taps,std::vector<cplx> &out)
{
    if (outputCount <= 0 || decimation <= 0 || taps.empty()) return false;
    const int half = (int)taps.size()/2;
    out.assign((size_t)outputCount,cplx(0.0,0.0));
    const double omega = -kTwoPi*mixHz/12000.0;
    std::vector<cplx> mixedTaps(taps.size());
    for (int k = -half; k <= half; ++k)
        mixedTaps[(size_t)(k+half)] = taps[(size_t)(k+half)]*cplx(std::cos(omega*k),std::sin(omega*k));
    cplx osc(1.0,0.0);
    const cplx step(std::cos(omega*decimation),std::sin(omega*decimation));
    bool any = false;
    for (int m = 0; m < outputCount; ++m)
    {
        const int centre = m*decimation;
        cplx sum(0.0,0.0);
        for (int k = -half; k <= half; ++k)
        {
            const int idx = centre+k;
            if (idx >= 0 && idx < n)
            {
                sum += x[idx]*mixedTaps[(size_t)(k+half)];
                any = true;
            }
        }
        out[(size_t)m] = sum*osc;
        osc *= step;
        if ((m & 255) == 255)
        {
            const double mag = std::abs(osc);
            if (mag > 0.0) osc /= mag;
        }
    }
    return any;
}
inline void Fft(std::vector<cplx> &a,bool inverse)// radix-2, size power of two
{
    const size_t n = a.size();
    for (size_t i = 1, j = 0; i < n; ++i)
    {
        size_t bit = n >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) std::swap(a[i],a[j]);
    }
    for (size_t len = 2; len <= n; len <<= 1)
    {
        const double ang = kTwoPi/(double)len*(inverse ? 1.0 : -1.0);
        const cplx wl(std::cos(ang),std::sin(ang));
        for (size_t i = 0; i < n; i += len)
        {
            cplx w(1.0,0.0);
            for (size_t j = 0; j < len/2; ++j)
            {
                const cplx u = a[i+j], v = a[i+j+len/2]*w;
                a[i+j] = u+v;
                a[i+j+len/2] = u-v;
                w *= wl;
            }
        }
    }
    if (inverse) for (size_t i = 0; i < n; ++i) a[i] /= (double)n;
}

/* ---------------- search ---------------- */
struct Hypothesis
{
    double start;    // s from the buffer start (signal start)
    double frequency;// Hz of tone 0 at the middle of the transmission
    double drift;    // Hz/s
    double score;
};
struct ModeGeometry
{
    bool ft4;
    int symbols, samplesPerSymbol, tones, blockCount, blockLength;
    int positions[4];
    int patterns[4][7];
    double symbolSec, duration, spacing;
};
inline ModeGeometry Geometry(bool ft4)
{
    ModeGeometry g;
    g.ft4 = ft4;
    g.symbols = ft4 ? 103 : 79;
    g.samplesPerSymbol = ft4 ? 576 : 1920;
    g.tones = ft4 ? 4 : 8;
    g.blockCount = ft4 ? 4 : 3;
    g.blockLength = ft4 ? 4 : 7;
    const int pos[4] = {0, ft4 ? 33 : 36, ft4 ? 66 : 72, 99};
    const int costas[7] = {3,1,4,0,6,5,2};
    const int s4[4][4] = {{0,1,3,2},{1,0,2,3},{2,3,1,0},{3,2,0,1}};
    for (int b = 0; b < 4; ++b)
    {
        g.positions[b] = pos[b];
        for (int k = 0; k < 7; ++k) g.patterns[b][k] = ft4 ? (k < 4 ? s4[b][k] : 0) : costas[k];
    }
    g.symbolSec = g.samplesPerSymbol/12000.0;
    g.duration = g.symbols*g.symbolSec;
    g.spacing = 1.0/g.symbolSec;
    return g;
}
/* Returns the hypotheses, best first (at most 12). x = 12 kHz audio of the period
 * (sample 0 = period start), marker = search centre (Hz), maxRate = Hz/s.
 * budgetMs limits the time (MadModem: 280 ms FT8, 220 ms FT4). */
inline std::vector<Hypothesis> Search(const double *x,int n,bool ft4,double marker,double maxRate,double budgetMs)
{
    std::vector<Hypothesis> best;
    const ModeGeometry g = Geometry(ft4);
    if (n < (ft4 ? 72000 : 162000)) return best;
    typedef std::chrono::steady_clock Clock;
    const Clock::time_point begin = Clock::now();
    auto elapsedMs = [&]() { return std::chrono::duration<double,std::milli>(Clock::now()-begin).count(); };

    const int decimation = 12;
    const double rate = 1000.0;
    const double mixHz = marker+(g.tones-1)*g.spacing*0.5;
    static const std::vector<double> taps = WindowedSincLowpass(321,330.0,12000.0);
    std::vector<cplx> bb;
    if (!ComplexBaseband(x,n,n/decimation,decimation,mixHz,taps,bb)) return best;

    const double fStep = g.spacing/4.0;
    const double fLow = marker-35.0-maxRate*g.duration*0.5;
    const int fCount = (int)std::ceil((70.0+maxRate*g.duration)/fStep)+1;
    const int symbolN = g.samplesPerSymbol/decimation;
    const double startStep = ft4 ? 0.024 : 0.04;
    const double startLow = ft4 ? 0.0 : 0.10;
    const int startCount = ft4 ? 35 : 26;
    const int driftSteps = (int)std::ceil(maxRate/(ft4 ? 0.5 : 0.25));
    const int syncCount = g.blockCount*g.blockLength;

    auto retain = [&](const Hypothesis &h)
    {
        for (size_t i = 0; i < best.size(); ++i)
        {
            Hypothesis &old = best[i];
            if (std::fabs(old.start-h.start) < 0.075 && std::fabs(old.frequency-h.frequency) < g.spacing*0.6 &&
                    std::fabs(old.drift-h.drift) < (ft4 ? 1.0 : 0.5))
            {
                if (h.score > old.score) old = h;
                return;
            }
        }
        best.push_back(h);
        std::sort(best.begin(),best.end(),[](const Hypothesis &a,const Hypothesis &b) { return a.score > b.score; });
        if (best.size() > 12) best.resize(12);
    };
    // timings nearest to the nominal start (0.5 s) first
    std::vector<int> order((size_t)startCount);
    for (int i = 0; i < startCount; ++i) order[(size_t)i] = i;
    std::stable_sort(order.begin(),order.end(),[&](int a,int b)
    {
        return std::fabs(startLow+a*startStep-0.5) < std::fabs(startLow+b*startStep-0.5);
    });
    std::vector<double> grid((size_t)syncCount*(size_t)fCount);
    const int midBins = (int)std::ceil(50.0/fStep);
    for (size_t oi = 0; oi < order.size(); ++oi)
    {
        if (elapsedMs() > budgetMs*0.85) break;
        const int ti = order[oi];
        const double start = startLow+ti*startStep;
        // cpuTiming(): normalized energy of every sync tone at every frequency
        for (int b = 0; b < g.blockCount; ++b)
        {
            for (int k = 0; k < g.blockLength; ++k)
            {
                const int s = b*g.blockLength+k;
                const int first = (int)std::lround((start+(g.positions[b]+k)*g.symbolSec)*rate);
                for (int fi = 0; fi < fCount; ++fi)
                {
                    double value = -1e9;
                    if (first >= 0 && (size_t)(first+symbolN) <= bb.size())
                    {
                        const double omega = -kTwoPi*(fLow+fi*fStep+g.patterns[b][k]*g.spacing-mixHz)/rate;
                        const cplx step(std::cos(omega),std::sin(omega));
                        cplx osc(1.0,0.0), sum(0.0,0.0);
                        double power = 0.0;
                        for (int j = 0; j < symbolN; ++j)
                        {
                            const cplx v = bb[(size_t)(first+j)];
                            sum += v*osc;
                            power += std::norm(v);
                            osc *= step;
                        }
                        value = std::log1p(std::norm(sum)/(power+1e-18));
                    }
                    grid[(size_t)s*(size_t)fCount+(size_t)fi] = value;
                }
            }
        }
        auto symbolScore = [&](int b,int k,double frequency) -> double
        {
            const double bin = (frequency-fLow)/fStep;
            const int i = (int)std::floor(bin);
            if (i < 0 || i+1 >= fCount) return -1e9;
            const double fr = bin-i;
            const size_t row = (size_t)(b*g.blockLength+k)*(size_t)fCount;
            return grid[row+(size_t)i]*(1.0-fr)+grid[row+(size_t)i+1]*fr;
        };
        for (int fi = 0; fi <= midBins; ++fi)
        {
            const double midHz = marker-25.0+fi*50.0/midBins;
            double zeroScore = 0.0;
            for (int b = 0; b < g.blockCount; ++b)
                for (int k = 0; k < g.blockLength; ++k) zeroScore += symbolScore(b,k,midHz);
            zeroScore /= (double)syncCount;
            for (int di = -driftSteps; di <= driftSteps; ++di)
            {
                const double drift = di*maxRate/driftSteps;
                if (std::fabs(drift)*g.duration < g.spacing*0.35) continue;// no real drift: the normal decoder sees it
                double score = 0.0, weakest = 1e9;
                for (int b = 0; b < g.blockCount; ++b)
                {
                    double value = 0.0;
                    for (int k = 0; k < g.blockLength; ++k)
                    {
                        const double t = (g.positions[b]+k+0.5)*g.symbolSec-g.duration*0.5;
                        value += symbolScore(b,k,midHz+drift*t);
                    }
                    value /= (double)g.blockLength;
                    score += value;
                    weakest = std::min(weakest,value);
                }
                score /= (double)g.blockCount;
                if (score < (ft4 ? 1.0 : 1.15) || weakest < 0.80 || score < zeroScore+0.04) continue;
                Hypothesis h = {start,midHz,drift,score};
                retain(h);
            }
        }
    }
    return best;
}

/* ---------------- dechirp ---------------- */
/* Analytic copy of x (FFT once, reused for every hypothesis). */
inline void Analytic(const double *x,int n,std::vector<cplx> &a)
{
    size_t nfft = 1;
    while (nfft < (size_t)n) nfft <<= 1;
    a.assign(nfft,cplx(0.0,0.0));
    for (int i = 0; i < n; ++i) a[(size_t)i] = x[i];
    Fft(a,false);
    for (size_t i = 1; i < nfft/2; ++i) a[i] *= 2.0;
    for (size_t i = nfft/2+1; i < nfft; ++i) a[i] = cplx(0.0,0.0);
    Fft(a,true);
}
/* out = real( analytic * exp(-j*pi*drift*t^2) ), t from the middle of the
 * transmission: a linear drift becomes a constant frequency. */
inline void Dechirp(const std::vector<cplx> &a,int n,const Hypothesis &h,bool ft4,double *out)
{
    const ModeGeometry g = Geometry(ft4);
    const double ref = h.start+g.duration*0.5;
    for (int i = 0; i < n; ++i)
    {
        const double t = i/12000.0-ref;
        const double ph = -0.5*kTwoPi*h.drift*t*t;
        out[i] = (a[(size_t)i]*cplx(std::cos(ph),std::sin(ph))).real();
    }
}
// true if the message contains the call as a word
inline bool HasCall(const std::string &msg,const std::string &call)
{
    if (call.empty()) return false;
    size_t p = 0;
    while ((p = msg.find(call,p)) != std::string::npos)
    {
        const bool l = p == 0 || msg[p-1] == ' ' || msg[p-1] == '<';
        const size_t e = p+call.size();
        const bool r = e >= msg.size() || msg[e] == ' ' || msg[e] == '>' || msg[e] == '/';
        if (l && r) return true;
        p = e;
    }
    return false;
}
}
#endif
