# NBMODES-IC8TEM · changelog

[Italiano](it.md) · [English](en.md) · [العربية](ar.md) · [Català](ca.md) · [Čeština](cs.md) · [Dansk](da.md) · [Deutsch](de.md) · [Ελληνικά](el.md) · [Español](es.md) · [Eesti](et.md) · [Français](fr.md) · [עברית](he.md) · [हिन्दी](hi.md) · [Hrvatski](hr.md) · [Magyar](hu.md) · [Bahasa Indonesia](id.md) · [Íslenska](is.md) · [日本語](ja.md) · [한국어](ko.md) · [Lietuvių](lt.md) · [Latviešu](lv.md) · [Norsk bokmål](nb.md) · [Nederlands](nl.md) · [Polski](pl.md) · [Português](pt.md) · [Português (Brasil)](pt_BR.md) · [Română](ro.md) · [Русский](ru.md) · [Slovenčina](sk.md) · [Slovenščina](sl.md) · [Svenska](sv.md) · [ไทย](th.md) · **Türkçe** · [Українська](uk.md) · [اردو](ur.md) · [简体中文](zh.md) · [繁體中文](zh_TW.md)

[GitHub Releases](https://github.com/ic8tem/NBMODES-IC8TEM/releases)

## 1.19.0 sürümündeki yenilikler

### Kod çözme

- **MSK144:** MSHV kod çözücüsü artık MSK144'te de, WSJT-X'inkinin yanında çalışıyor. Ayrıca yeni olanlar: bilinen iki çağrı işaretinden yararlanma («a2» işareti), güçlü sinyalin altındaki zayıf sinyali arama ve daha derin hata düzeltme. Hepsi, daha önce çözülenlere eklenir.
- **FSK441:** iki çağrı işareti de doğru olan tam bir «(N)» satırı QSO'yu ilerletir. Tanınabilir hiçbir şey içermeyen satırlar gridir. **Okunmayan: N**, okunamayan son 20 pingi saklar: bir tıklamayla yeniden denenir.
- **FT8, daha çok zayıf sinyal:** geç aşamada daha çok geçiş var; ağır olanlar yalnızca hızlı PC'lerde çalışır. Sınırdaki sinyaller «?» ile gri gösterilir: otomatik yanıt başlatmaz ve PSK Reporter'a gitmezler.
- **FT8, dB'ler WSJT-X gibi:** güçlü istasyonlara gönderilen raporlar eskisinden yüksek.
- **FT4:** zayıf sinyaller için bir geçiş daha ve PC için daha az iş. Hassas motor her zaman açıktır, seçilecek bir şey yoktur.
- **QO-100 ve uydular:** **Kayma kurtarma** açıkken, 144 MHz ve üstünde frekansı kayan FT8 sinyalleri kurtarılır. Varsayılan olarak kapalıdır, yalnızca hızlı PC'ler içindir.
- **Q65:** kaç periyodun ortalamasının alındığı görünür. EME'de, ortak Ay penceresinin bitmesine 10, 3 ve 1 dakika kala bir uyarı gelir.
- **Bir satır ne kadar güvenilir:** fareyi bir FT8 veya FT4 satırının üzerinde bekletin; ipucu «kesin», «iyi» veya «sınırda» der.

### Gönderim güvenliği

- **PTT bekçisi** (Windows): NBMODES çökerse veya zorla kapatılırsa, ayrı küçük bir program PTT'yi bırakır.
- **Operatörsüz TX:** seçtiğiniz dakikadan sonra durur. Varsayılan olarak kapalıdır, Ayarlar › Genel içindedir.
- **Yeniden başlamayan kod çözücü:** NBMODES açık kalır, TX'i durdurur ve 5, 15 ve 60 saniye sonra yeniden dener. MSK144'te göndermeye devam edebilirsiniz.
- **Multi Answer**, NBMODES başladığında her zaman kapalıdır.
- **QSO sırasında kapatma:** **QSO bitince kapat** seçilebilir.
- **Hound:** kaç dakika çağrılacağı Ayarlar'dan belirlenir.

### Pencereler

- **Her zaman görünen menü** (IK0NHT, Pierluigi): menüyü gizleyen kutu artık yok.
- **Çalışılan istasyonların üstü her mesajda çizili** (IZ8EDJ, Oreste), yalnızca CQ ve 73'te değil.
- **«Sizi çağırıyor» uyarısı** (IZ0BTV, Simone): «CQ: None» ile, biri sizi çağırdığı sürece ekranda kalır. Birkaç uyarı varsa sırayla görünürler.
- **İki yüksek karşıtlıklı tema**, siyah ve beyaz; koyu temalar da daha kolay okunuyor.
- **Ctrl ve fare tekerleği** çözümlerin yazı boyutunu değiştirir. Dönüşümlü satır gölgesi Görünüm menüsündedir.
- **Çift dinleme** (IK0NHT): «[S]», yalnızca SDR'nin duyduğu satırları işaretler. Geniş bant dinleme 160 ve 80 metreyi de kapsar.

### Log, ağ ve dosyalar

- **eQSL, QRZ ve Club Log:** ağ yokken QSO'lar bekler ve sonra kendiliğinden gönderilir. Log penceresindeki **Gönderilmeyen**, hangilerinin eksik olduğunu ve nedenini gösterir. Bir düzeltmeden sonra NBMODES, QSO'nun yeniden gönderilip gönderilmeyeceğini sorar.
- **eQSL parolası** artık açık metin olarak değil, sistem anahtar zincirinde durur. Daha eski bir sürüme dönerseniz yeniden yazmanız gerekir.
- **Bantlara göre ABD eyaletleri:** çalışılan ve onaylanan eyaletlerin tablosu, Log penceresinin menüsünde.
- **JTAlert ve GridTracker**, filtrelerin gizlediği satırları da alır. Başka bir program artık NBMODES'i kapatamaz.
- **KiwiSDR:** duydukları artık PSK Reporter'a veya LiveCQ'ya gitmez.
- **Kaydedilen WAV dosyaları:** en fazla 5 GB ya da sizin seçtiğiniz boyut. İlk seferinde, herhangi bir şey silinmeden üç gün önce bir uyarı gelir.
- **Son 10 dakikanın sesi** yeniden çözülebilir. Varsayılan olarak kapalıdır.
- **Bozulan ayarlar:** NBMODES önceki bir günün kopyasını kendiliğinden geri koyar ve bunu size bildirir.
- **WSJT-X yapılandırmaları** tam profil olarak içe aktarılabilir.

### Daha hafif

- MSHV motorları 71-78 MB daha az bellek ayırıyor ve log diske çok daha seyrek yazılıyor.

Bu özellikler bir bilgisayarda test edildi, henüz havada değil. Kullanırsanız, nasıl gittiğini bize anlatın.

---

## 1.18.0 sürümündeki yenilikler

### QSO'lar ve kod çözme

- **Multi Answer, kapalı kalan TX** (IZ0BTV, Simone): NBMODES artık kendiliğinden CQ'ya dönüyor; karşı istasyon RR73'ünüzü kaçırıp raporu tekrarladığında da. Log, TX'in neden kapandığını yazıyor. RR73, «CQ:» kapalıyken de hemen yeniden gönderilir.
- **Birkaç slotlu Multi Answer** (IW0QOX, Andrea): QSO'yu zaten bitirmiş istasyonlara bir RR73 daha değil, 73 gönderiliyor.
- **Şüpheli lokatör:** FT8 ve FT4'te bir «⚠» işareti, çağrı işaretinin ülkesinden uzak bir lokatörü gösterir. Satır kalır, ama yeni kare sayılmaz.
- **CQ olmadan çağrı işareti ve lokatör** (IZ7NLJ, Fabio): «IZ0DZX JN61» artık Japonya olarak görünmez; ülke, çağrı işaretinin ülkesidir.
- **Birleşik çağrı işaretinin 73'üne çift tıklama** (IZ7NLJ): «IU5SEY/7 \<E21EIC\> 73» gibi bir satırda artık E21EIC çağrılır. Eskiden önceki DX kalırdı ve 73 ona giderdi.
- **MSK144:** sinyalin fazının kaydığı pinglerde bir deneme daha yapılır. Önceki kod çözücüyü değiştirmeden ona eklenir.
- **FSK441, ikinci kod çözücü (N):** artık varsayılan olarak açık, güncelleyenlerde de bir kez açılır. Kapatırsanız kapalı kalır.
- **FT8, daha az yanlış rapor:** kod çözücünün önceki periyottan taşıdığı raporlar artık yok.
- **Hound uyarısı:** normal FT8 çağrı frekansında Hound veya SuperHound açıksa bir mesaj bunu bildirir.

### Pencereler

- **Daha iyi uyum sağlayan pencereler:** aynı boyut her zaman aynı görünümü verir ve düğmeler kenardan taşmak yerine daralır.
- **Her görünümde aynı komutlar.** Tek bir moda ait komutlar yalnızca o modda görünür.
- **QSO ve kare sayacı**, kullanılan mod için.
- **Log penceresi tarih ve saate göre sıralı** (IC8FAX).
- **Tüm satırlarda renk** (IK3BNO, Emiliano): başlangıçta açık, güncelleyenlerde de bir kez açılır.
- **Ölçeği üstte olan şelale** (IC8AIK, Mario): isteğe bağlı, spektrumun çizgiler ve saat düğmesinde.
- **Koyu temalar:** «daha önce çalışıldı» yeşili daha koyu ve yazı okunuyor.
- **\< \> içindeki çağrı işaretleri daha küçük** (IZ7NLJ): Görünüm menüsünde bir seçenek, varsayılan olarak kapalı. Uzun satırlar daha az yer kaplar ve ülke daha kolay okunur.
- **Frekans listesi** (IZ7NLJ): yazı tipini ve hizalamasını Ayarlar › Genel içinden seçersiniz. Frekanslar sayfasında üç iç sekme ile Bant ve Mod filtreleri var; 1024x768'de bile okunuyor.
- **JTDX görünümü** (IZ7NLJ): iki çözüm penceresi arasındaki çubuk daha sağa sürüklenebilir.

### Telsiz ve SDR

- **Moda tıklama** (IK0NHT, Pierluigi): başka bir program telsizi LSB veya CW'de bıraktıysa, telsizi data moduna geri alır.
- **SDR olarak IC-7610** (IK0XBX): tek bir giriş, «IC-7610 (otomatik)», doğru yolu kendisi bulur.
- **KiwiSDR ve ağ SDR'leri:** web sayfasının adresini yapıştırın; son kullanılan ve favori alıcılar saklanır.
- **Daha fazla alıcıyla MAP65 ve QMAP:** RTL-SDR, Airspy, HackRF, SoapySDR ve HPSDR, iki antenle de. Linrad eskisi gibi çalışır. SDR, telsizin IF çıkışında olsa bile telsizi izlerler.
- **Sekmelerde geniş bant** (IK0NHT): HF ve 50 MHz, transverterli VHF, MAP65 ve QMAP, her biri kendi kanallarıyla.
- **MSKMAP, deneysel:** SDR'nin tüm genişliğinde MSK144 çözen ayrı bir program. Bir istasyona çift tıklayın: NBMODES çağrı işaretini doldurup oraya gider; TX'i siz açarsınız.
- **Profiller** (DK5EW): çağrı işareti ve lokatör hazır doldurulmuştur ve bir düğme başka bir telsiz için profil oluşturur. **Tek telsiz için profile dönüştür…**, yalnızca çağrı işaretini değiştiren bir profile kendi telsizini ve sesini verir.

### Ağ ve log

- **N6NU'nun LiveCQ'su:** çözümlerinizi gönderebilir ve başkalarınınkini okuyabilirsiniz. Varsayılan olarak kapalıdır.
- **DX cluster** (IC8FAX): yazı tipi seçimi, ayarlar aynı pencerede, her QSO için otomatik spot (varsayılan olarak kapalı).
- **LoTW** (DD0VF, Steffen): istediğiniz bitiş tarihi; seçenekler Filtreler'den de açılır.
- **QRZ ve Club Log** (IU8MHG, Gianni): anahtarla birlikte kopyalanan boşluklar silinir ve anahtar menüden yeniden yazılabilir.
- **Log4OM ve CQRLOG'dan QSO aktarma:** frekans, gün ve saat doğru. Daha önce CQRLOG'dan veya başka bir SQLite logundan aktardıysanız, yeniden aktarmadan önce o QSO'ları silin, yoksa iki kez görünürler.
- **Daha doğru ABD eyaleti:** bir kare birden çok eyalete yayılıyorsa CALL3'teki lokatör kullanılır ve eyalet loga da yazılır. Log penceresinin menüsündeki **Eksik ABD eyaletlerini tamamla…** eski QSO'ları tamamlar: önce sayıları gösterir ve onay ister.
- **Kaydedilen WAV dosyaları** yalnızca **1 gün** de saklanabilir: Dosya › Kaydet › Kaydedilen WAV dosyalarını sakla.

### Daha hafif

- CALL3.TXT'nin saatlik kaydı yaklaşık 3,5 saniyeden 0,3 saniyeye iniyor. Komut paneli artık her TX başında ve sonunda yeniden ölçülmüyor. FT8 ve FT4 dışında yaklaşık 50 MB boşalıyor.

Bu özellikler bir bilgisayarda test edildi, henüz havada değil. Kullanırsanız, nasıl gittiğini bize anlatın.
