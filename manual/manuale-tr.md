---
title: "NBMODES-IC8TEM — Kullanım kılavuzu"
subtitle: "Sürüm 1.19.0 · Ocak 2027"
lang: tr
toc-title: "İçindekiler"
---

# NBMODES nedir

NBMODES-IC8TEM, amatör telsiz dijital modları için bir programdır. **WSJT-X 3.3.0-beta8** (K1JT ve WSJT ekibi) tabanlıdır ve onun tüm modlarını ve kod çözücülerini korur. **JTDX** ve **MSHV**'den (LZ2HV) alınan işlevleri ve VHF, meteor scatter, EME ve HF DX çalışması için özel olarak yazılmış başka işlevleri ekler.

Program **eski PC'ler için de** tasarlanmıştır: Windows 7, 4 GB RAM ve 2 çekirdek yeterlidir. Her ağır işlev PC'nin gücüne göre kendini ayarlar; RAM ve CPU kullanımı **Yardım › Kaynaklar (RAM ve CPU)…** içinde görülür.

Kısaca, WSJT-X ile karşılaştırıldığında şunları elde edersiniz:

- sağda bir komut sütunu ve küçük ekranlar için otomatik düzenleri olan yeniden tasarlanmış bir ana pencere;
- her periyodu başka kod çözücülerle yeniden okuyup en zayıf sinyalleri kurtaran FT8/FT4 **geç aşaması**;
- MSHV'nin **Multi Answer** özelliği (aynı anda birden fazla QSO, birleşik mesajlar) ve **Av W&P+**;
- MSHV'nin meteor scatter modları (FSK441, JTMS, ISCAT, JT6M) ve pingler için bir **MS ekranı**;
- KST sohbeti, DX cluster, aircraft scatter, EME penceresi, rotor, tropo/Es açılma uyarıları;
- SDR kaynakları (SDRplay, TCI I/Q, ExtIO, rtl_tcp, SDRangel, KiwiSDR, SpyServer) ve HF'de **geniş bant dinleme**;
- şüpheli AP çözümlerini onaylanana kadar bekleten **a priori filtresi**;
- onaylı otomatik güncellemeler, ayrıntılı bir log ve sorun bildirme düğmesi.

Bu kılavuz program içinde de açılır: **Yardım › NBMODES kılavuzu…** tıklanabilir bir içindekiler, arama (Ctrl+F) ve yazdırmak için **PDF'yi aç** düğmesi olan bir pencere gösterir.

> **Adlar hakkında.** Bu kılavuzda komutlar Türkçe göründükleri gibi yazılmıştır: *Menü › Alt menü › Öğe*. Başka bir dil kullanırsanız adlar değişir ama yerleri aynı kalır. 1.11.0'dan itibaren her görünümde tek bir menü vardır, **☰** (ayrıca **Ctrl+Shift+M**): *Dosya › …*, *☰ › Dosya › …* anlamına gelir.

# 1.19.0 sürümündeki yenilikler

## Kod çözme

- **MSK144:** MSHV kod çözücüsü artık MSK144'te de, WSJT-X'inkinin yanında çalışıyor. Ayrıca yeni olanlar: bilinen iki çağrı işaretinden yararlanma («a2» işareti), güçlü sinyalin altındaki zayıf sinyali arama ve daha derin hata düzeltme. Hepsi, daha önce çözülenlere eklenir.
- **FSK441:** iki çağrı işareti de doğru olan tam bir «(N)» satırı QSO'yu ilerletir. Tanınabilir hiçbir şey içermeyen satırlar gridir. **Okunmayan: N**, okunamayan son 20 pingi saklar: bir tıklamayla yeniden denenir.
- **FT8, daha çok zayıf sinyal:** geç aşamada daha çok geçiş var; ağır olanlar yalnızca hızlı PC'lerde çalışır. Sınırdaki sinyaller «?» ile gri gösterilir: otomatik yanıt başlatmaz ve PSK Reporter'a gitmezler.
- **FT8, dB'ler WSJT-X gibi:** güçlü istasyonlara gönderilen raporlar eskisinden yüksek.
- **FT4:** zayıf sinyaller için bir geçiş daha ve PC için daha az iş. Hassas motor her zaman açıktır, seçilecek bir şey yoktur.
- **QO-100 ve uydular:** **Kayma kurtarma** açıkken, 144 MHz ve üstünde frekansı kayan FT8 sinyalleri kurtarılır. Varsayılan olarak kapalıdır, yalnızca hızlı PC'ler içindir.
- **Q65:** kaç periyodun ortalamasının alındığı görünür. EME'de, ortak Ay penceresinin bitmesine 10, 3 ve 1 dakika kala bir uyarı gelir.
- **Bir satır ne kadar güvenilir:** fareyi bir FT8 veya FT4 satırının üzerinde bekletin; ipucu «kesin», «iyi» veya «sınırda» der.

## Gönderim güvenliği

- **PTT bekçisi** (Windows): NBMODES çökerse veya zorla kapatılırsa, ayrı küçük bir program PTT'yi bırakır.
- **Operatörsüz TX:** seçtiğiniz dakikadan sonra durur. Varsayılan olarak kapalıdır, Ayarlar › Genel içindedir.
- **Yeniden başlamayan kod çözücü:** NBMODES açık kalır, TX'i durdurur ve 5, 15 ve 60 saniye sonra yeniden dener. MSK144'te göndermeye devam edebilirsiniz.
- **Multi Answer**, NBMODES başladığında her zaman kapalıdır.
- **QSO sırasında kapatma:** **QSO bitince kapat** seçilebilir.
- **Hound:** kaç dakika çağrılacağı Ayarlar'dan belirlenir.

## Pencereler

- **Her zaman görünen menü** (IK0NHT, Pierluigi): menüyü gizleyen kutu artık yok.
- **Çalışılan istasyonların üstü her mesajda çizili** (IZ8EDJ, Oreste), yalnızca CQ ve 73'te değil.
- **«Sizi çağırıyor» uyarısı** (IZ0BTV, Simone): «CQ: None» ile, biri sizi çağırdığı sürece ekranda kalır. Birkaç uyarı varsa sırayla görünürler.
- **İki yüksek karşıtlıklı tema**, siyah ve beyaz; koyu temalar da daha kolay okunuyor.
- **Ctrl ve fare tekerleği** çözümlerin yazı boyutunu değiştirir. Dönüşümlü satır gölgesi Görünüm menüsündedir.
- **Çift dinleme** (IK0NHT): «[S]», yalnızca SDR'nin duyduğu satırları işaretler. Geniş bant dinleme 160 ve 80 metreyi de kapsar.

## Log, ağ ve dosyalar

- **eQSL, QRZ ve Club Log:** ağ yokken QSO'lar bekler ve sonra kendiliğinden gönderilir. Log penceresindeki **Gönderilmeyen**, hangilerinin eksik olduğunu ve nedenini gösterir. Bir düzeltmeden sonra NBMODES, QSO'nun yeniden gönderilip gönderilmeyeceğini sorar.
- **eQSL parolası** artık açık metin olarak değil, sistem anahtar zincirinde durur. Daha eski bir sürüme dönerseniz yeniden yazmanız gerekir.
- **Bantlara göre ABD eyaletleri:** çalışılan ve onaylanan eyaletlerin tablosu, Log penceresinin menüsünde.
- **JTAlert ve GridTracker**, filtrelerin gizlediği satırları da alır. Başka bir program artık NBMODES'i kapatamaz.
- **KiwiSDR:** duydukları artık PSK Reporter'a veya LiveCQ'ya gitmez.
- **Kaydedilen WAV dosyaları:** en fazla 5 GB ya da sizin seçtiğiniz boyut. İlk seferinde, herhangi bir şey silinmeden üç gün önce bir uyarı gelir.
- **Son 10 dakikanın sesi** yeniden çözülebilir. Varsayılan olarak kapalıdır.
- **Bozulan ayarlar:** NBMODES önceki bir günün kopyasını kendiliğinden geri koyar ve bunu size bildirir.
- **WSJT-X yapılandırmaları** tam profil olarak içe aktarılabilir.

## Daha hafif

- MSHV motorları 71-78 MB daha az bellek ayırıyor ve log diske çok daha seyrek yazılıyor.

Bu özellikler bir bilgisayarda test edildi, henüz havada değil. Kullanırsanız, nasıl gittiğini bize anlatın.

# 1.18.0 sürümündeki yenilikler

## QSO'lar ve kod çözme

- **Multi Answer, kapalı kalan TX** (IZ0BTV, Simone): NBMODES artık kendiliğinden CQ'ya dönüyor; karşı istasyon RR73'ünüzü kaçırıp raporu tekrarladığında da. Log, TX'in neden kapandığını yazıyor. RR73, «CQ:» kapalıyken de hemen yeniden gönderilir.
- **Birkaç slotlu Multi Answer** (IW0QOX, Andrea): QSO'yu zaten bitirmiş istasyonlara bir RR73 daha değil, 73 gönderiliyor.
- **Şüpheli lokatör:** FT8 ve FT4'te bir «⚠» işareti, çağrı işaretinin ülkesinden uzak bir lokatörü gösterir. Satır kalır, ama yeni kare sayılmaz.
- **CQ olmadan çağrı işareti ve lokatör** (IZ7NLJ, Fabio): «IZ0DZX JN61» artık Japonya olarak görünmez; ülke, çağrı işaretinin ülkesidir.
- **Birleşik çağrı işaretinin 73'üne çift tıklama** (IZ7NLJ): «IU5SEY/7 \<E21EIC\> 73» gibi bir satırda artık E21EIC çağrılır. Eskiden önceki DX kalırdı ve 73 ona giderdi.
- **MSK144:** sinyalin fazının kaydığı pinglerde bir deneme daha yapılır. Önceki kod çözücüyü değiştirmeden ona eklenir.
- **FSK441, ikinci kod çözücü (N):** artık varsayılan olarak açık, güncelleyenlerde de bir kez açılır. Kapatırsanız kapalı kalır.
- **FT8, daha az yanlış rapor:** kod çözücünün önceki periyottan taşıdığı raporlar artık yok.
- **Hound uyarısı:** normal FT8 çağrı frekansında Hound veya SuperHound açıksa bir mesaj bunu bildirir.

## Pencereler

- **Daha iyi uyum sağlayan pencereler:** aynı boyut her zaman aynı görünümü verir ve düğmeler kenardan taşmak yerine daralır.
- **Her görünümde aynı komutlar.** Tek bir moda ait komutlar yalnızca o modda görünür.
- **QSO ve kare sayacı**, kullanılan mod için.
- **Log penceresi tarih ve saate göre sıralı** (IC8FAX).
- **Tüm satırlarda renk** (IK3BNO, Emiliano): başlangıçta açık, güncelleyenlerde de bir kez açılır.
- **Ölçeği üstte olan şelale** (IC8AIK, Mario): isteğe bağlı, spektrumun çizgiler ve saat düğmesinde.
- **Koyu temalar:** «daha önce çalışıldı» yeşili daha koyu ve yazı okunuyor.
- **< > içindeki çağrı işaretleri daha küçük** (IZ7NLJ): Görünüm menüsünde bir seçenek, varsayılan olarak kapalı. Uzun satırlar daha az yer kaplar ve ülke daha kolay okunur.
- **Frekans listesi** (IZ7NLJ): yazı tipini ve hizalamasını Ayarlar › Genel içinden seçersiniz. Frekanslar sayfasında üç iç sekme ile Bant ve Mod filtreleri var; 1024x768'de bile okunuyor.
- **JTDX görünümü** (IZ7NLJ): iki çözüm penceresi arasındaki çubuk daha sağa sürüklenebilir.

## Telsiz ve SDR

- **Moda tıklama** (IK0NHT, Pierluigi): başka bir program telsizi LSB veya CW'de bıraktıysa, telsizi data moduna geri alır.
- **SDR olarak IC-7610** (IK0XBX): tek bir giriş, «IC-7610 (otomatik)», doğru yolu kendisi bulur.
- **KiwiSDR ve ağ SDR'leri:** web sayfasının adresini yapıştırın; son kullanılan ve favori alıcılar saklanır.
- **Daha fazla alıcıyla MAP65 ve QMAP:** RTL-SDR, Airspy, HackRF, SoapySDR ve HPSDR, iki antenle de. Linrad eskisi gibi çalışır. SDR, telsizin IF çıkışında olsa bile telsizi izlerler.
- **Sekmelerde geniş bant** (IK0NHT): HF ve 50 MHz, transverterli VHF, MAP65 ve QMAP, her biri kendi kanallarıyla.
- **MSKMAP, deneysel:** SDR'nin tüm genişliğinde MSK144 çözen ayrı bir program. Bir istasyona çift tıklayın: NBMODES çağrı işaretini doldurup oraya gider; TX'i siz açarsınız.
- **Profiller** (DK5EW): çağrı işareti ve lokatör hazır doldurulmuştur ve bir düğme başka bir telsiz için profil oluşturur. **Tek telsiz için profile dönüştür…**, yalnızca çağrı işaretini değiştiren bir profile kendi telsizini ve sesini verir.

## Ağ ve log

- **N6NU'nun LiveCQ'su:** çözümlerinizi gönderebilir ve başkalarınınkini okuyabilirsiniz. Varsayılan olarak kapalıdır.
- **DX cluster** (IC8FAX): yazı tipi seçimi, ayarlar aynı pencerede, her QSO için otomatik spot (varsayılan olarak kapalı).
- **LoTW** (DD0VF, Steffen): istediğiniz bitiş tarihi; seçenekler Filtreler'den de açılır.
- **QRZ ve Club Log** (IU8MHG, Gianni): anahtarla birlikte kopyalanan boşluklar silinir ve anahtar menüden yeniden yazılabilir.
- **Log4OM ve CQRLOG'dan QSO aktarma:** frekans, gün ve saat doğru. Daha önce CQRLOG'dan veya başka bir SQLite logundan aktardıysanız, yeniden aktarmadan önce o QSO'ları silin, yoksa iki kez görünürler.
- **Daha doğru ABD eyaleti:** bir kare birden çok eyalete yayılıyorsa CALL3'teki lokatör kullanılır ve eyalet loga da yazılır. Log penceresinin menüsündeki **Eksik ABD eyaletlerini tamamla…** eski QSO'ları tamamlar: önce sayıları gösterir ve onay ister.
- **Kaydedilen WAV dosyaları** yalnızca **1 gün** de saklanabilir: Dosya › Kaydet › Kaydedilen WAV dosyalarını sakla.

## Daha hafif

- CALL3.TXT'nin saatlik kaydı yaklaşık 3,5 saniyeden 0,3 saniyeye iniyor. Komut paneli artık her TX başında ve sonunda yeniden ölçülmüyor. FT8 ve FT4 dışında yaklaşık 50 MB boşalıyor.

Bu özellikler bir bilgisayarda test edildi, henüz havada değil. Kullanırsanız, nasıl gittiğini bize anlatın.

# 1.11.0 sürümündeki yenilikler

1.11.0 arayüzü düzene sokar (her görünümde tek bir ☰ menüsü, her görünümde aynı komutlar, menülerde ipuçları), JTDX'ten vurgulamayı ve çok daha eksiksiz bir ayar aktarımını getirir, otomatik güncellemeleri ve kaydedilen dosyaların temizliğini güvenli hâle getirir; ayrıca sıcak noktalara rotor, KiwiSDR ve SpyServer ile cluster ve uçaklar için metin pencereleri ekler. Yeni bir işlev kapalı olduğu sürece çözümler, dosyalar ve ekran eskisi gibi kalır.

## 1.11.0'a nasıl geçilir (önce bunu okuyun)

- **1.9.0 veya 1.10.0 kullanıyorsanız 1.19.0'ı bir kez elle kurmanız gerekir.** Bu sürümler yeni güncelleme paketini (`.nbmpkg2`) görmez. Kurulum programını GitHub'daki NBMODES-IC8TEM sürümler (releases) sayfasından indirin: 64 bit Windows için **x64** (`NBMODES-IC8TEM-1.19.0-windows-x64-setup.exe`), 32 bit Windows için **x86** (`NBMODES-IC8TEM-1.19.0-windows-x86-setup.exe`); yani sizde olanla aynı türü. Eski sürümün üzerine kurun: ayarlar ve log korunur.
- **Bundan sonra güncellemeler onaylı ve otomatiktir**: NBMODES yeni sürümü kendisi indirir ve kontrol eder, sonra **«Install now?»** («Şimdi kurulsun mu?») diye sorar ve yalnızca istasyon boştayken kurar (**Kontrol araçları** bölümünde «Otomatik güncellemeler»e bakın).
- Yeni paket adı 32 bit sürümü kullananları korur: eskiden 64 bit paketi alma riskleri vardı ve bu durumda NBMODES artık başlamıyordu.

## Tek bir ☰ menüsü ve menü ipuçları

- **Her görünümde tek bir menü.** Normal ve JTDX görünümlerinde üstteki mavi çubukta yalnızca **☰ Menü** vardır (Dosya, Görünüm, Kod Çöz… sözcükleri artık orada değil); kompakt ve MSHV görünümlerinde bildiğiniz **☰** düğmesi vardır. **Ctrl+Shift+M** onu her görünümde açar. En üstte **Automation** (otomasyon) bulunur: Multi Answer, Av W&P+, Wait and Pounce, CQ'ya yanıt, DXpedition (Fox/Hound), Lokatörler ve DXCC; altında eskisi gibi Dosya, Görünüm, Kod Çöz, Aksesuarlar, Araçlar, Profiller ve Yardım. Automation öğeleri Aksesuarlar'da da kalır. Bu kılavuzda «Dosya › …», «☰ › Dosya › …» anlamına gelir. Klavye kısayolları değişmedi.
- **Menu tooltips** (menü ipuçları): fareyi bir menü öğesinin üzerinde durdurursanız ne yaptığını, yayın yaptırıp yaptırmadığını ve neden gri olduğunu görürsünüz. **☰ › Görünüm › Menu tooltips** ile kapatılır (varsayılan olarak açık).
- Sekmeli pencerelerde sekme adları artık kesilmiyor.

## Görünümler: her yerde aynı komutlar

- **Bir komut her görünümde aynıdır**: Oto Sıra, Yalnızca CQ, F Tol, «Tx CQ» ve TX Frek. Sabit (JTDX görünümünde adı **Tx/Rx Split**) her görünümde aynı şekilde çalışır; asıl komut gri olduğunda kopyaları da gridir. Bir görünüm açık olan bir komutu göstermiyorsa bunu söyler: «⚠ Active, not shown here: …» («açık, burada gösterilmiyor: …»).
- **Mavi çubukta profil, mod ve bant**: profil adının yazılı olduğu **profil seçici** (yanındaki «+» ile yeni profil oluşturulur) üstteki mavi çubukta, başlığın hemen ardından ve ☰ Menü'den öncedir. Mavi çubuk çok darsa (yaklaşık 900 pikselden dar pencereler) profil seçicinin yerini altta profil adını taşıyan bir düğme alır; kompakt ve MSHV görünümlerinde bu düğme alt şerittedir. Mod ve bant satırları **Görünüm › Show the Mode and Band rows** (mod ve bant satırlarını göster) ile veya **Ayarlar › Çeşitli › Mode and Band rows:** (mod ve bant satırları: Otomatik / **Always shown** — her zaman gösterilir / **Always hidden** — her zaman gizlenir) ile gizlenebilir. **Otomatik** (varsayılan) ile pencere 1100 pikselden darsa gizlenirler; gizlendiklerinde mavi çubukta, düğmelerdekiyle aynı mod ve bantları içeren **Mod** ve **Bant** açılır listeleri görünür.
- **Küçük pencerelerde normal görünüm**: yaklaşık 1440×900'ün altında Durum sütunu bir **Durum** düğmesine katlanır; 1100 pikselin altında çözüm pencereleri genişler.
- **Kompakt görünüm**: Multi Answer kapalıyken kartın komutlarını içeren **Commands** (komutlar) kutusu vardır ve düğmelerin altında her zaman **Vol RX**, **Vol TX** ve **TX Frek. Sabit** bulunur.
- **JTDX görünümü**: çözümlerle sağ bölüm arasındaki ayırıcı taşınabilir ve konumu kaydedilir; Fox kartı 1024×768'de tamamen görünür.
- **Üç sütunlu JTDX görünümü**: 15" ekranlarda (1366×768, 1280×720) Bant Aktivitesi, RX Frekansı ve komutlar yan yana durur. **JTDX view, two columns** (JTDX görünümü, iki sütun) **☰ › Görünüm › Ana pencere düzeni** içindeki ikinci seçenektir: çözümler tam genişlikte yan yana, komutlar altta bir şeritte. 1366 piksele kadar Multi Answer kartı daha kompakttır.
- **İlk başlatmada ekranı kaplayan pencere**: ilk seferde ana pencere ekranı kaplayarak açılır; sonra kapatıldığı hâliyle yeniden açılır.
- **MSHV görünümü**: yer azaldığında önce spektrum küçülür, böylece çözümler ve komutlar tam kalır; MSK144'e geçerken komutlar artık yerinden kaymıyor.
- **Daha dar spektrum**: 4:3 monitörlerde şelale 1024 pikselde 0-3000 Hz'e kadar daralır, başlık alt satıra geçer ve JTDX'teki gibi **Scale** (ölçek) kutusu vardır.
- Varsayılan olarak **0-3000 Hz ses spektrumu**: ilk açılışta spektrum 0-3000 Hz gösterir ve **Başlangıç** başlıkta her zaman görünür kalır. **Kod çözme** ise her zaman en az 4000 Hz'e kadar uzanır: 3000 Hz'in üzerindeki sinyaller spektrumda görünmeseler de çözülür.
- **Ayrı pencerede MS ekranı** üçte bir daha küçük, yazı boyutu aynı.
- **Yalnızca tıklamadan sonra tekerlek**: Vol RX, Vol TX, AGC ve güç, fare tekerleğiyle yalnızca kaydırıcıya tıkladıktan sonra değişir; böylece fare üzerlerinden geçerken yanlışlıkla değiştirmezsiniz.

**Ana pencere** bölümüne bakın.

## Her görünümde Fox, Hound, SuperFox ve SuperHound

**☰ › Automation** ve **☰ › Kod Çöz › Mod** içinde **DXpedition (Fox/Hound)** alt menüsü: tek bir seçim işaretlidir (Kapalı, Hound, SuperHound, Fox, SuperFox); ayrıca «Fox duyulduğunda otomatik Hound» ve «Normal FT8'de de SuperFox'u tanı» vardır; kırmızı bir düğme durumu gösterir. Fox veya SuperFox ile Multi Answer kapanır ve normal FT8 ile geri gelir. FT8'den çıkınca Fox ve Hound, TX Etkinleştir ile birlikte kendiliğinden kapanır.

## Filtreler, Bypass, vurgulama ve kırmızı satırlar

- Her görünümde Bant Aktivitesi başlığında **Bypass düğmesi**: bir anlığına her şeyi gösterir; Filtreler ve CQ/73 ile asla aynı anda açık olmaz.
- **Her görünümde aynı dinleme bloğu**: Derinlik, NB2, ZAP, AGCc, Filtreler, Bypass, CQ/73 ve **More…** (daha fazla); **☰ › Kod Çöz** menüsü de aynı gruplara göre sıralanmıştır (**Signal cleaning** — sinyal temizleme, **Lines to show** — gösterilecek satırlar, Meteor saçılımı). Hiçbir seçenek kaldırılmadı.
- JTDX'teki gibi **Highlight callsigns, grids and countries** (çağrı işaretlerini, gridleri ve ülkeleri vurgula): aradığınız satırlar seçtiğiniz renkte italik büyük harflerle gösterilir, hiçbir şey gizlenmez. JTDX görünümünde «çağrı işaretleri / gridler / ülkeler» satırları artık gizlemek yerine vurgular.
- **Sizi çağıran her zaman kırmızıdır**: her görünümde ve pencerede kırmızı arka plan ve siyah metin.
- **Uzunluk sınırı olmayan filtre kutuları**; DXCC filtrelerinde kısa ülke adı da çalışır («Germany»).
- «Yalnızca CQ/73» filtresi SWL görünümünde ve onaylanmış AP satırlarında da çalışır.

**Renkler, bildirimler ve filtreler** bölümüne bakın.

## JTDX'ten daha eksiksiz aktarım

**☰ › Dosya › Ayarları WSJT-X / JTDX / MSHV'den içe aktar…** artık JTDX'ten iki renk takımını (açık ve koyu), mesaj filtrelerini, Aranan listelerini, uyarıları ve 8 karaktere kadar lokatörü getirir; TCI sesle TCI üzerinden TX sesini de açar. Aranan ülkeleri (WAE varlıkları dahil), çağrı işaretlerini veya ülkeleri gizleyen JTDX filtrelerini (JTDX'te açıksa), **Hide partially transmitted messages** (kısmen gönderilmiş mesajları gizle) ayarını ve FT8 geçiş sayısını da alır. Parolalar ve token'lar asla alınmaz. **Kurulum ve ilk başlatma** bölümüne bakın.

## Kod çözme

- **Birleşik çağrı işaretleri**: çok iş parçacıklı FT8 kod çözücüsünde varsayılan olarak açık olan ek bir bellek, birleşik çağrı işaretli veya «< >» içeren daha fazla satır bulur.
- **JTDX rc9 ön ucu** ve **ek olarak WSJT-X b8**: FT8 kod çözücüsünün iki deneysel seçeneği, varsayılan olarak kapalı.
- **MSK144**: bir ping yalnızca bir kez çözülür, çift satır olmaz.
- **Lokatör arama** (Arama düğmesi, Ctrl+L, çift tıklama) CALL3.TXT'nin bir milyonuncu satırından sonra da çalışır: eskiden OM6KDD'den sonraki çağrı işaretleri bulunamıyordu.
- **En az 4000 Hz'e kadar kod çözme**: eskiden 3200 Hz'de duran geç aşama ve ikinci SDR kanalı da artık bu sınıra kadar çözer.
- **Tx CQ hemen gri olur**: çağrı işareti birleşik hâle gelince, Ayarlar kapanınca ve alt profil değişince de; CQ frekansı yalnızca **Tx CQ** açıkken yazılabilir.
- **Açık iki NBMODES**: geç aşama çözümleri artık iki kopya arasında karışmıyor.

## Telsiz ve CAT

- **DX'in frekansında TX**: yeni **Allow TX on the same frequency as the DX** («DX ile aynı frekansta TX'e izin ver»; *Ayarlar › Genel*, **Davranış** kutusu) kutusu, güncelleyenler için de **varsayılan olarak açıktır**. FT8 ve FT4'te WSJT-X'in QRM önleyici durdurması kalktı: DX'i kendi frekansında çağırırsanız ve o başkasına yanıt verirse TX devam eder. Durdurma Fox/Hound'da, yarışmalarda, Av W&P+ ile ve Multi Answer ile kalır. WSJT-X ve JTDX davranışını istiyorsanız işareti kaldırın. IK0NHT'nin isteği.
- **Telsizi programdan açıp kapatma**, JTDX'teki gibi: **☰ › Araçlar › Radio power** (telsiz gücü) ve **Ayarlar › Telsiz** içinde iki kutu.
- **«Taklit» (Fake It) split**: başka bir kullanımdan kalan VFO B artık gönderme frekansı olmuyor; gönderme frekansı PTT'den önce kontrol edilir.
- **CAT olmadan** program son kullanılan frekanstan başlar.
- **ALC**: Vol TX sınırı sabit kalır ve ALC'yi yalnızca 0 veya %100 olarak gönderen telsizlerde artık düşmez.
- **TX Etkinleştir açıkken bir spota çift tıklama**: bant değişir ve TX Etkinleştir kapanır, böylece eski mesaj yeni bantta yayına çıkmaz.
- Linux'ta ses kartı açılır listesi kaydırma çubuklu normal bir listedir.
- **TCI'daki telsizler**: SDR programı (ExpertSDR, Thetis…) bağlantı açıkken yanıt vermeyi keserse veya RX sesi artık gelmezse NBMODES bunu fark eder, durum çubuğunda bildirir ve her 5 saniyede bir kendiliğinden yeniden bağlanır; bağlantı geri gelene kadar yayın yapmaz.
- **Aynı telsizde ikinci bir NBMODES**: başka bir NBMODES aynı telsizi zaten kontrol ediyorsa (aynı COM portu veya aynı TCI), ikinci kopya **CAT olmadan, yalnızca dinleme** modunda başlar: sesi alır, telsizi kontrol etmez ve yayın yapmaz. Ayarlar değişmez.
- **Sürücüde takılan CAT**: telsiz 45 saniye yanıt vermezse bir uyarı ne yapılacağını söyler (USB kablosunu birkaç saniye çıkarın); NBMODES kendiliğinden yeniden bağlanır. Kırmızı kutudaki **Ayrıntılar** bağlantısı son Hamlib mesajlarını gösterir ve Hamlib hatası tek bir cümleyle yazılır.
- **Takılı kalan kopya**: bir NBMODES kopyası kapanırken takılı kaldıysa, başlangıçta onu kapatıp normal şekilde başlatabilirsiniz.
- **Kendiliğinden düzeltilen saat**: PC saati ileri veya geriyse NBMODES sapmayı NTP sunucusuyla (hiçbir sunucu yanıt vermezse çözümlerin ortalama DT'siyle) ölçer ve Windows saatine dokunmadan alış ve yayın için 3 saniyeye kadar düzeltir. **Ana pencere** bölümündeki «Saat ve periyot» kısmına bakın.

## Log

- Loglanan her QSO'dan sonra durum çubuğu «QSO with … logged (band mode)» («… ile QSO loglandı (bant mod)») yazar.
- Logdaki RX frekansı RX sesiyle hesaplanır ve Log QSO penceresinde **TX Frequency** (TX frekansı) alanı vardır: PA1HD'nin QO-100 için fikirleri.
- Log penceresi her QSO'dan sonra güncellenir.

## SDR, geniş bant dinleme, cluster ve uçaklar

- **KiwiSDR** (I/Q ve ses) ve **SpyServer**: ağ alıcıları, yalnızca alış.
- HF geniş bant dinlemede **DX alerts** (DX uyarıları) sekmesi: çağrılacak her DX için, duyulduğu bantlar ve modlarla bir satır.
- Doğru sayaçlar ve uzak alıcılar için bir frenle **SDR + telsiz çift dinleme**.
- **Programla aynı mimaride ExtIO**: 64 bit NBMODES (x64) 64 bit ExtIO DLL'lerini, 32 bit NBMODES (x86) 32 bit ExtIO DLL'lerini yükler (HDSDR için yapılanların neredeyse tamamı). Yanlış mimarideki bir DLL açık bir mesaj verir: DLL ile aynı mimarideki NBMODES'u kurun.
- Sunucunun metnini gösteren **Telnet cluster** penceresi ve airplanes.live, VHF e Superiori ve OpenSky ile tüm alışverişi gösteren **Aircraft data** (uçak verileri) penceresi.
- İkinci kanal ve geniş kanallar ayrı bir iş parçacığında: dört veya daha fazla kanalla yaklaşık dörtte bir daha az CPU.

## Rotor ve «Station» penceresi

- **☰ › Araçlar › Station (rotator, power, SWR)…** (istasyon: rotor, güç, SWR): rotor (Turn, Stop, To DX, Long path düğmeleri) ve telsizden gelen güç ölçer tek pencerede.
- Meteor scatter modlarında **A/B sıcak noktalarına rotor**; taraf sked başında seçilir.

## MSHV gibi makrolar

MSHV'deki gibi Tx1–Tx7 makroları, MSK144, FT8, FT4, Q65 ve JT65 için de, Ayarlar'ın **Tx Makrolar** sekmesindedir; **☰ › Araçlar › MS macros (as MSHV)…** (MS makroları, MSHV gibi) o sekmeyi açar. Varsayılan makrolar öncekiyle aynı mesajları verir.

## Az RAM'li PC'lerde bellek

- **Şelale ve ekran kartı**: bazı ekran kartlarında GPU'nun çizdiği şelale sürekli bellek alıyordu. Artık NBMODES bunu fark eder, çizimi işlemciye taşır ve durum çubuğunda bildirir. **☰ › Görünüm › Görünüm › Şelale ve spektrum çizimi › Otomatik (uygunsa GPU)** ile 7 gün sonra GPU'yu yeniden dener; **Her zaman GPU ile** seçeneğiyle GPU'da kalır.
- **Panel geçmişi**: 4 GB veya daha az RAM'li PC'lerde çözüm panelleri son 1000 satırı tutar (1.13'e kadar 2000; 4 GB'den fazla RAM'li 32 bit sürümde 2000), böylece uzun oturumlarda bellek büyümez.
- **Daha hızlı CALL3.TXT**: saniyenin bir kesrinde okunur, geç aşama bellekte ikinci bir kopyasını tutmaz ve dosya en fazla saatte bir ve kapanışta kaydedilir.

## Kapanış, donmalar ve loglar

- **Kapanışta artık donma yok**: telsiz en fazla 10 saniye beklenir ve CALL3.TXT arka planda yazılır; telsiz veya bir bağlantı yanıt vermese bile NBMODES kapanır.
- **Donma uyarısı**: NBMODES 60 saniye donmuş kalırsa «NBMODES is not responding» («NBMODES yanıt vermiyor») penceresi bunu söyler ve Masaüstü'nde IC8TEM'e gönderilecek bir destek zip dosyası hazırlar. **Wait** (bekle) veya **Kapat** seçebilirsiniz.
- **«Preparing the callsign list…»** («çağrı işareti listesi hazırlanıyor…»): NBMODES çağrı işareti listesini yeniden okurken bu satır durum çubuğunda görünür, böylece program donmuş gibi görünmez.
- **Ayrıntılı loglar**: son 30 gün saklanır, sonra kendiliğinden silinir.

## Daha güvenli güncellemeler ve kaydedilen dosyalar

- **Onaylı güncellemeler**: yalnızca resmî sürümler, oluşturulacak token yok, asla yayın sırasında değil, indirilen tek bir kopya, kurulumdan önce yedek kopya ve bir şey ters giderse önceki sürüme dönüş.
- **Kaydedilen dosyaların temizliği**: «Kaydedilen dosyaları 30 gün sonra kaldır» ve «Kaydedilen WAV dosyalarını sakla» yalnızca programın verdiği adları taşıyan dosyaları siler; eskiden birincisi klasördeki tüm eski dosyaları siliyordu.
- **Güncelleme kontrolü en fazla günde bir kez**: NBMODES her başlatmada GitHub'a sormaz; **Şimdi denetle** her zaman hemen kontrol eder.
- **Açılış ekranı**: **Do not show this again** (bunu bir daha gösterme) işaretlediyseniz her yeni sürümde bir kez yeniden görünür; kutu artık tıklamayı her zaman alır.

## 1.11.0'ın son eklemleri

- **Yetişemeyen PC'lerde** (madde 490): ilk kod çözme 4000 yerine 3000 Hz'e kadar çıkar, sonra döngüler ve duyarlılık azaltılır; PC'nin yeniden boş payı olunca program kendiliğinden 4000 Hz'e döner. **Kod çözme** bölümündeki «Yavaş PC'ler: aday listesini seyreltme» kısmına bakın.
- **JTDX görünümü** (madde 500): **Arama** ve **Ekle** düğmelerinin altında DX'in azimutunu ve uzaklığını görürsünüz (**Az** ve **km**; MS modlarında ayrıca **HOT** ve **El**), JTDX'teki gibi. Tx1–Tx6 düğmeleri dar bir pencerede de okunur, ayrı **Durum ve kod çözme** penceresi ana pencerenin yanında açılır.
- **Kompakt görünüm: «Beni kim alıyor»** (madde 503): Multi Answer kapalıyken kartında **Beni kim alıyor** bulunur; PSK Reporter'a göre sizi alan son istasyonlar (çağrı işareti, dB, uzaklık, kaç dakika önce). «en yeni/en uzak» sıralamayı değiştirir, ⧉ tam listeyi açar; tam liste **Pencereler › Beni alan istasyonlar (PSK Reporter)** içinde de vardır.
- **Kırmızı/mavi vurgu yok** (madde 502): WSJT-X Improved'dan kalan kırmızı (DX çağrı işareti) ve mavi (DX lokatörü) vurgular her görünümde kaldırıldı; Ayarlar'daki iki kutu da gitti.
- **Multi Answer** (madde 499): kuyruktan alınan ve hiç yanıt vermeyen bir istasyon 3 çağrıdan sonra bırakılır; daha önce yanıt vermiş olan «Bir slotu bırakmadan önceki deneme sayısı» ayarına uyar. Yeniden çağırırsa kuyruğa geri döner. Bant telsizin düğmesiyle değiştirilirse Multi Answer ve Av W&P+ durur.
- **FT-847** (madde 504): **PWR ve SWR'yi oku ve göster** kutusunu işaretleyin (Ayarlar › Telsiz) ve telsizin METER tuşunu PO'ya getirin: yayında NBMODES gücü JTDX gibi gösterir (yaklaşık watt). FT-847'nin gücü CAT ile ayarlanamaz: **Güç** kaydırıcısının yerinde «Güç: telsizden» yazısı vardır.
- **CAT portu** (madde 499): CAT COM portu kaybolursa geri geldiğinde program kendiliğinden yeniden bağlanır (TX kapalı kalır). Yanlış telsiz modunu NBMODES kendisi düzeltir (madde 497). Yalnızca dinleme kopyasında **CAT Testi** kırmızı kalır («Telsiz zaten kullanımda») (madde 491).
- **Yardım ve ilk başlatma** (madde 491): **Yardım › Açılış ekranını yeniden göster**; yeni bir sürümün ilk başlatmasında haberleri ve **Kılavuzu aç** düğmesini içeren küçük bir pencere yalnızca bir kez görünür; ikinci MS ekranının kendi ayarları vardır; JTDX'ten aktarım telsizin açılıp kapanmasını da (RigPower) getirir; destek zip dosyasının adı `NBMODES-support-…zip`'tir.
- **Yayın sırasında takılma** (madde 494): NBMODES yayın sırasında 15 saniyeden uzun takılı kalırsa PTT'yi ve sesi kendiliğinden bırakır ve **TX Etkinleştir**'i kapatır: siz yeniden açana kadar yayın yeniden başlamaz.
- **Disk** (madde 494): ayrıntılı loglar toplamda 200 MB'ı geçmez; diskte 500 MB'tan az yer kalırsa NBMODES bir günden eski kaydedilmiş WAV dosyalarını siler (son güne ait olanları asla).
- **Ses ve bekleme modu** (madde 495): ses durursa 5 sn sonra bir uyarı ve yeni bir deneme; bekleme modundan sonra program **TX Etkinleştir**'i kapatır, telsizi ve sesi yeniden bağlar (saat düzeltmesi bekleme modu sayılmaz); UDP portu zaten doluysa bir pencere yeni portlar önerir veya başkalarını arar.
- **Kendini onarma** (madde 496): kapanan bir kod çözücü kendiliğinden yeniden başlar; kilitli bir ADIF logu: yedek dosya ve yeni deneme; ekran dışında kalan pencereler ekrana geri gelir. Antivirüs kod çözücüyü veya DLL'lerinden birini karantinaya alırsa NBMODES kapanmaz: bir uyarı hangi dosyanın eksik olduğunu ve nasıl geri getirileceğini (veya yeniden kurulacağını) söyler, **Yeniden dene** düğmesiyle; dosya yokken sabit kırmızı bir yazı hatırlatır ve ona tıklamak uyarıyı yeniden açar.
- **Bellek, ALL.TXT, çiftler, .ini** (madde 497 ve 499): az belleği olan 32 bit sürüm biraz bellek boşaltır ve bir kez uyarır; ALL.TXT ayda bir dosyadır; çift bir QSO uyarıyla birlikte yine de loglanır; bozulmuş bir ayar .ini dosyası yedek kopyayla kendiliğinden değiştirilir.
- **Testler (`--test-mode`)** (madde 492): NBMODES internetten hiçbir şey indirmez (CALL3, LoTW, cty.dat, Hamlib, örnekler, DXpedition takvimi). Öğrenilen lokatörler `CALL3-in-attesa.txt` dosyasına ve kapanışta CALL3.TXT'ye gider; sonunda yinelenen blokları olan bir CALL3.TXT kayıp vermeden kendiliğinden temizlenir; elle girilen, sabit ve cluster girişleri artık spotlarla değişmez.

### JTAlert'i NBMODES-IC8TEM ile kullanma

JTAlert NBMODES-IC8TEM'i henüz adıyla tanımaz: başlarken WSJT-X'i (`wsjtx.exe`) arar ve UDP portunu onun ayarlarından alır. Bu yüzden NBMODES'tan önce WSJT-X'i bir kez başlatın.

1. WSJT-X'te Settings › Reporting içinde «UDP Server» adresini ve portunu not edin (genellikle `127.0.0.1` ve `2237`); «Accept UDP requests» açık kalsın.
2. NBMODES'ta aynı sekmede: **aynı adres ve aynı port**, «Accept UDP requests» açık ve «Identify as WSJT-X over UDP» açık. NBMODES'u kapatın.
3. WSJT-X'i, sonra JTAlert'i başlatın; JTAlert bağlanana kadar bekleyin.
4. WSJT-X'i kapatın; **JTAlert çalışmaya devam etsin**.
5. NBMODES'u açın: birkaç saniye sonra JTAlert çözümleri, uyarıları ve loglanan QSO'ları alır ve JTAlert'te bir çağrı işaretine çift tıklamak NBMODES'ta ona yanıt verir.

WSJT-X ile NBMODES'u asla aynı UDP portunda veya aynı telsizle birlikte çalıştırmayın. Port ikisinde de aynı olmalıdır ve JTAlert onu yalnızca başlarken okur: değiştirirseniz her şeyi kapatıp yeniden başlatın. JTAlert'i yeniden başlatırsanız 3-5. adımları tekrarlayın. «Identify as WSJT-X over UDP» açık kalsın. `--rig-name` ile her ikisi için de aynı adı kullanın. JTAlert 2.100 ve sonrası Windows 7 veya 8'de çalışmaz.

## Teşekkür

**NB2** (NR0V, LZ2HV, DL2FW) ve **ZAP** (K1JT ve WSJT Development Group) filtrelerinin fikir sahiplerine, QO-100 fikirleri için PA1HD'ye ve bu sürümü deneyen testçilere teşekkürler: IK0LYL, IZ1DNQ, IU1MJS, IW1ACL, IV3DXW, IK3BNO, IZ0BTV, IK5AEQ, IK3JLT, IC8FAX, IZ7AUH, IT9RWB, IW1DQS, IZ0JNY ve diğerleri. Testçiler **Teşekkürler** bölümünde de yer alır.

# 1.5.0 sürümündeki yenilikler

- **MSHV görünümü** (*Görünüm › Ana pencere düzeni › MSHV görünümü*): MSHV'deki gibi tek bir pencere; MS ekranı pencerenin içinde (geçerli ve önceki periyot, Ton/Kontrast, 2D/1D, D1/D2, Hız, Başlangıç ve Bant, Kaydet 1/Kaydet 2, ZAP, NB2), Bant Aktivitesi ve RX Frekansı yan yana. Normal veya kompakt görünüme aynı menüden dönülür.
- **Icom LAN**: *Ayarlar › Telsiz* içinde yeni «Icom LAN» telsizi: ağ kablosu üzerinden CAT, PTT ve 48 kHz ses, ses kartı veya USB kablosu olmadan; kullanıcı adı ve parola sistem anahtar zincirinde, model kendiliğinden tanınır. *Henüz gerçek bir telsizle test edilmedi.*
- **Tek Filtreler penceresi**: WSJT-X'in Filtreler sekmesi artık NBMODES Filtreler penceresinin bir parçası; gizlenecek anahtar kelimeler ve çağrı işaretleri tek bir alanda.
- **Meteor scatter**: «Hızlı Grafik» artık *Görünüm › Meteor scatter ekranı* adını taşıyor; ekran seçilen ping'i artık büyütmüyor, bir «Beyaz çizgi seviyesi» kaydırıcısı (±20 dB) var ve «Ping kod çözmeleri» paneli artık yok. MSK144/FSK441'de TX düğmesinde «TX 1st/odd» / «TX 2nd/even» yazar. Ekrana tıklamanın kod çözmesi ayrı çalışır ve artık pencereyi dondurmaz.
- **MSK144**: her ping hemen hem WSJT-X hem MSHV çözücüsüne gider ve hemen Bant Aktivitesi'nde görünür; meteor scatter modlarında hiçbir filtre satır kaldırmaz; «Otomatik» her zaman iki çözücüyü de kullanır.
- **Yeni KST sohbeti**: açılır listede oda, mesafeye göre filtreler, «Bana», «Yalnızca bu modda QRV», «Çalışılanları gizle»; mesajlar sıkışık bir tabloda ve DX çağrısı, Sked?, Burada QRV, rotor, aircraft scatter için düğmeler.
- **JTDX 2.2.160 gibi çözümler**: varsayılan renkler JTDX'ten alındı; CQ/73 satırlarında arka plan noktada biter; renkli satırlarda metin açık arka planlarda siyah, koyu arka planlarda beyazdır, tema değiştirildikten sonra da. Bir periyot hiç satır göstermezse gri çizgisi kalmaz: yerini sonraki periyodun çizgisi alır.
- **Menüler**: gün olmadan «FT8 Activity»; «FT8 AGC dengeleme» hemen «Yanlış kod çözmeleri azalt»ın altında; iki karşılaştırma testi (benchmark) *Araçlar › Testler ve karşılaştırmalar* içinde; tema adları çevrildi.
- **Ayrıntılı log**: dosya yalnızca son günü tutar, gerisi arşive gider (*Dosya › Ayrıntılı günlük*).
- **EME ve test tezgâhı**: Doppler, MSHV-IC8TEM ile ve bağımsız bir hesaplamayla karşılaştırıldı (NBMODES 10 GHz'e kadar doğru); Q65-60D ve Echo benzetilmiş sinyallerle test edildi; LDPC(128,90) ile LDPC(174,91) karşılaştırması `docs/LDPC-128-90-vs-174-91.md` içinde.
- **Linux**: yalnızca x86_64 paketi kaldı.

# 1.4.1 ve 1.4.2 sürümlerindeki yenilikler

- **JTDX tarzı çözümler**: pozitif ve negatif DT aynı sütunda; LoTW noktalı karakter periyodun gri çizgisinden hemen sonra gelir; ardından ülke ve a priori etiketi (a1…a9, (L)). Bir yenilik (DXCC, kare, önek, çağrı işareti) tüm satırın arka planını renklendirir, kalın olarak.
- **Kompakt görünüm**: frekans, saat ve «TX 00/30» yalnızca üst şeritte; altı büyük düğme 2×3 ızgarada; dar Tx1–Tx6 ve sağlarında bir sütunda Vol RX, AGC, Vol TX ve seviye; «TX 00/30»ın yanında bir **Filtreler** düğmesi (tıklama = filtreler açık/kapalı, yeşil = açık; sağ tıklama = filtreler penceresi).
- **Normal görünüm**: büyük düğmelerin yanında yer olmadığında ses seviyeleri Tx1–Tx6'nın sağında bir sütuna gider. Daha küçük büyük düğmeler (10 pt) ve daha dar yan kenar boşlukları.
- **«Leylak» (Malva) teması**, *Görünüm › Tema* içinde.
- **JTDX 2.2.160'taki gibi FT8**: AGC dengeleme (*Kod Çöz › FT8 AGC dengeleme*, varsayılan olarak kapalı: yalnızca telsizin AGC'si açıkken açın) ve otomatik DT merkezi.
- **Multi Answer**: slottan daha fazla RR73 olduğunda yalnızca RR73'ü gerçekten yayına çıkan QSO'lar loglanır.
- **CALL3.TXT**: 1.324.009 çağrı işaretli tek bir dosya (indirilen kaynaklar, IC8TEM'in loglarından sabit lokatörler, vhf.csv, JTDX call3) ve istasyonların bildirdiği lokatörleri düzelten **DM4X** cluster'ı.
- **FT8 Activity**: UTC olarak gün ve saat, akşamın sonunda veya kapanışta gönderilecek ADIF özeti, birkaç kaynağın karşılaştırılmasından gelen lokatör (FT8 Activity bölümüne bakın).
- **Geniş bant dinleme**: Frekanslar alanı «7.074.000», «14074 kHz», «28.074FT4» biçimlerini de kabul eder ve neyi anlamadığını söyler.
- **EME**: gerçek TX frekansıyla, 1 kHz adımlarla ±999,999 MHz'e kadar Tx Shift.
- **Linux**: Arch Linux ARM (aarch64) ve Arch/Manjaro/EndeavourOS (x86_64) için paketler, kurulum programı (`sudo pacman -U …`) veya kurmadan kullanılacak arşiv (`./nbmodes.sh`).

# Kurulum ve ilk başlatma

## Kurulum

1. `NBMODES-IC8TEM-1.19.0-windows-x64-setup.exe` (64 bit Windows) veya `…-windows-x86-setup.exe` (32 bit Windows) kurulum programını çalıştırın ve adımları izleyin. NBMODES, WSJT-X ve JTDX'in yanına onlara dokunmadan kurulur: klasörler, ayarlar ve loglar ayrıdır. 1.9.0 veya 1.10.0 kullanıyorsanız «1.11.0'a nasıl geçilir» bölümünü okuyun.
2. Kurulum programı SDRplay API'sini ve ExtIO için Icom DLL'ini içermez: gerekiyorsa üreticilerin sitelerinden indirin.
3. İlk başlatmada **otomatik kabul testi** çalışır: sesi, CAT'i, test WAV dosyalarında kod çözücüyü, klasörleri ve ağı kontrol eder ve sonucu ayrıntılı loga yazar (`COLLAUDO` satırları). Asla yayın yapmaz.

## İlk başlatmada açılış ekranı ve ana pencere

NBMODES başlarken **açılış ekranı** görünür. **Do not show this again** (bunu bir daha gösterme) kutusunu işaretlerseniz artık görmezsiniz, ancak 1.11.0'dan itibaren **her yeni sürümde bir kez** yeniden görünür. İlk başlatmada ana pencere **ekranı kaplayarak** açılır; sonra kapatıldığı hâliyle yeniden açılır.

## Yönlendirmeli ilk başlatma

İlk başlatmada bir pencere adım adım şunları önerir:

- WSJT-X, JTDX veya MSHV'den **ayarları içe aktarma** (**Dosya › Ayarları WSJT-X / JTDX / MSHV'den içe aktar…**). Diğer programların dosyaları yalnızca okunur: bir önizleme görürsünüz ve ayarlar Tamam'a bastığınızda geçerli olur. JTDX'ten renkler (açık ve koyu), mesaj filtreleri, Aranan listeleri, uyarılar ve 8 karaktere kadar lokatör, Aranan ülkeler (IT9 Sicilya gibi WAE varlıkları da), çağrı işaretlerini veya ülkeleri gizleyen JTDX filtreleri (yalnızca JTDX'te açıksa: çağrı işaretleri **Ignore List** (yok sayılanlar listesi) içine, ülkeler DXCC filtrelerine gider), **Hide partially transmitted messages** (kısmen gönderilmiş mesajları gizle) ve FT8 geçiş sayısı da gelir; parolalar ve token'lar asla alınmaz;
- QLog, Log4OM, CQRLOG'dan veya bir ADIF dosyasından **logu içe aktarma** (**Dosya › Log › QSO'ları içe aktar**). Orijinal loga asla dokunulmaz;
- **çağrı işareti, lokatör ve ses kartını** kontrol etme. Ses kartı yoksa hemen bir uyarı bunu söyler.

Her şeyi baştan yapmak için aynı adımlardan geçen **Dosya › Yönlendirmeli yeniden yapılandırma…** kullanın.

## İstasyon profilleri

Birden fazla telsiz veya istasyon kullanıyorsanız her WSJT-X yapılandırması bir **profildir**. **☰ › Profiller** menüsü bunları listeler: etkin olan işaretlidir, diğerleri tek tıklamayla etkinleştirilir (telsiz, ses ve profilin tüm ayarları birlikte değişir).

**Çağrı işaretine göre alt profiller** başka bir şeydir: yalnızca çağrı işaretini ve lokatörü değiştirirler (örneğin evde IC8TEM, portatifte IC8TEM/P) ve çözümler yerinde kalır. Normal ve JTDX görünümlerinde bunları üstteki mavi çubukta, başlığın hemen ardındaki **profil seçici** ile seçersiniz: menüsü profilleri listeler (etkin olanın yanında işaret vardır) ve **New profile…** (yeni profil), **Edit this profile…** (bu profili düzenle) ve **Delete this profile…** (bu profili sil) öğelerini içerir; yanındaki **«+»** yeni bir profil oluşturur. Mavi çubuk çok darsa (yaklaşık 900 pikselden dar pencere) profil seçicinin yerini altta profil adını taşıyan bir düğme alır; kompakt ve MSHV görünümlerinde bu düğme alt şerittedir. Yayın yaparken veya yarım kalmış bir QSO varken geçiş reddedilir.

# Ana pencere

## Pencerenin alanları

- **Bant Aktivitesi** (solda): periyodun tüm çözümleri.
- **RX Frekansı**: alış frekansınızdaki ve devam eden QSO'nun satırları.
- **Komut kartı**: Tx1–Tx6 mesajları, frekans, saat, büyük düğmeler (TX Etkinleştir, TX'i Durdur, Monitör, Tune), RX ve TX ses seviyeleri.
- **Sağ sütun**: katlanabilir **Durum**, **Kuyruklar ve listeler**, **Kod Çöz**, FT8 Activity ve Filtreler kartları. Genişletmek veya daraltmak için kenardaki şeridi sürükleyin; çift tıklama otomatik genişliğe döndürür.
- **Mod ve bant düğmeleri**: üstte veya sağda bir sütunda (**Görünüm › Bantlar ve modlar sağda**). **Görünüm › Mod ve bant düğmeleri…** ile hangi düğmelerin gösterileceğini seçersiniz. Satırlar sığmazsa veya **Görünüm › Show the Mode and Band rows** (mod ve bant satırlarını göster) kapalıysa **Mod** ve **Bant** üstteki mavi çubukta açılır listelere dönüşür (*Ayarlar › Çeşitli › Mode and Band rows:* Otomatik / Always shown / Always hidden; Otomatik, pencere genişliği 1100 pikselin altındayken satırları gizler).
- **Spektrum**: varsayılan olarak 0-3000 Hz gösterir; kod çözme yine de en az 4000 Hz'e kadar uzanır (geç aşama ve ikinci SDR kanalı da; alt sınır **Başlangıç** değerini izler).

## Otomatik düzen ve küçük ekranlar

**Görünüm › Ana pencere düzeni** üç seçenek sunar:

- **Otomatik**: NBMODES düzeni pencerenin genişliğine ve yüksekliğine göre seçer;
- **Tam yükseklikte Bant Aktivitesi**: çözümler solda tam yükseklikte, komutlar sağda;
- **Klasik**: WSJT-X düzeni.

Aynı menünün «Görünüm» bölümünde görünümü seçersiniz: **Normal görünüm**, **Kompakt görünüm**, **MSHV görünümü** veya **JTDX görünümü**. 1.11.0'dan itibaren komutlar her görünümde aynıdır; açık olup görünümde gösterilmeyen bir komut «⚠ Active, not shown here: …» («açık, burada gösterilmiyor») olarak listelenir.

**JTDX görünümü** JTDX'teki gibidir: Bant Aktivitesi solda tam yükseklikte, komutlar RX Frekansı'nın üstünde ve altında, dar düğmelerle. 1.12.0'dan beri üç ve iki sütunlu biçimler yoktur.

Seçilen düzen pencereye sığmazsa NBMODES sığan en yakın düzeni kullanır ve bunu loga yazar («Disposizione finestra» satırı).

### Kompakt görünüm (yan yana iki NBMODES)

**Görünüm › Kompakt görünüm** (Ctrl+Shift+P), 1920×1080 bir ekranda iki NBMODES'u yan yana tutmak içindir, örneğin her telsize bir tane. Menü çubuğu ve düğmeler yerine tek bir satır vardır:

- **☰** menüyü açar; her görünümdekiyle aynıdır (Ctrl+Shift+M ile de) ve en üstte **Automation** vardır;
- **örnek adı** (`-r` ile verilen, örneğin `nbmodes.exe -r "IC-9700"`) kendi renginde; renk aynı zamanda satırın üst kenarıdır ve **Görünüm › Örnek rengi…** ile değiştirilir;
- **Bant** ve **Mod** açılır listeleri, ardından frekans, UTC saati, TX periyodu, ses seviyesi ve CAT durumu.

Bant Aktivitesi solda tam yüksekliği alır; sağda RX Frekansı, komut kartı ve altında **Multi Answer** kalır (kapalıyken: **Aç** düğmeli küçük bir kart); Multi Answer kapalıyken kartın komutlarını içeren **Commands** (komutlar) kutusu vardır ve düğmelerin altında her zaman **Vol RX**, **Vol TX** ve **TX Frek. Sabit** bulunur. Durum, Kuyruklar ve listeler ve Kod Çöz kartları, gösterge ve düğmeler kaybolur. WSPR'de kart sütunu kalır. Tam pencereye dönmek için Ctrl+Shift+P'ye tekrar basın.

1600×900'den küçük ekranlarda **Ayarlar › Genel › Ekran** içinde **Küçük ekran** öğesi vardır: daha ince düğmeler ve alanlar ve 8 punto MS Shell Dlg 2 yazı tipi. **Otomatik** ile program başlangıçta karar verir.

## Durum kartı

**Durum** kartı bir ızgarada şunları gösterir: telsiz ve CAT, TX, güç ve SWR, mevcut etkinlik, son yayın, Doppler, ağ, ses, RAM ve CPU kullanımı. Telsiz yanıt vermezse, ses 10 saniyeden uzun süre yoksa veya CAT yanıtları kaybederse uyarı açılır pencerede değil burada görünür.

## Saat ve periyot

- Büyük **UTC saati** PC saatini gösterir. NTP sunucusundan sapma («NTP +0.03 s», varsayılan `pool.ntp.org`, sağ tuşla değiştirilir) sağ alttaki şerittedir ve ±0,5 s'nin ötesinde kırmızı olur.
- **Otomatik saat düzeltmesi** (1.11.0'dan itibaren): NBMODES saati NTP sunucusuyla (veya 30 dakikadan uzun süredir hiçbir sunucu yanıt vermediyse FT8/FT4 çözümlerinin ortalama DT'siyle) ölçer ve ±3 s'ye kadar **kendiliğinden düzeltir**; her periyotta bir adım, yayın veya Tune sırasında asla. Yalnızca kendi periyotlarını kaydırır (alış, yayın, çözümlerin UTC zamanı); Windows saatine dokunulmaz. Düzeltme kaydedilmez. Ana pencerenin sağ üstündeki küçük bir pencere hiçbir şeyi engellemeden uyarır, örneğin «⚠ Saat 0.72 s ileri (NTP)»; **Correct … s** (… s düzelt) ve **Remove correction** (düzeltmeyi kaldır) düğmeleri ile **Otomatik düzelt** kutusu vardır. Saat 3 s'den fazla kaymışsa Windows saatini düzeltmenizi söyler (*Ayarlar › Saat ve dil › Tarih ve saat › Şimdi eşitle*).
- Alt şeritteki **NTP sapmasına sağ tıklama**: **Otomatik düzelt** (varsayılan olarak açık; kapalıyken NBMODES yalnızca uyarır), **Remove correction (… s)** (düzeltmeyi kaldır) ve başka bir sunucu seçmek için **NTP sunucusu...**.
- **Periyot çubuğu** sizin periyodunuzda yeşil, alışta gri ve yayında kırmızıdır.
- **TX 15/45** (veya 00/30) kutusu dakikanın hangi yarısında yayın yaptığınızı söyler.

## Frekans: tıklamalar ve tekerlek

Frekansta (QRG) şunları yapabilirsiniz:

- JTDX'teki gibi bir **rakama sol tıklayarak** onu azaltmak ve **sağ tıklayarak** artırmak;
- tıklamadan fare **tekerleğini** kullanmak: bir rakamın üzerinde o rakamı değiştirir, başka yerde ±1 kHz kaydırır. Frekans son adımdan 150 ms sonra telsize gider. Yayın sırasında tekerlek bir şey yapmaz.

# Ayarlar

**Dosya › Ayarlar...** veya **F2** ile açılır. Alış sırasında açarsanız açılma periyodun sonunu bekler: çözüm kaybetmezsiniz. Küçük ekranlarda pencere ekranın içinde kalır ve her sayfa kaydırılır.

> **Alanlarda tekerlek.** Bir sayı kutusu veya açılır liste değerini tekerlekle **yalnızca alana tıkladıktan sonra** değiştirir. Tıklamadan tekerlek sayfayı kaydırır: hiçbir şey yanlışlıkla değişmez.

## Telsiz (CAT)

- Telsizi, portu ve hızı WSJT-X'teki gibi seçin. SDR telsizler için **TCI** vardır (ExpertSDR, SunSDR ve uyumlular), RX ve TX sesi yeniden başlatmadan TCI üzerinden.
- **CAT araması**: hangi ayarları kullanacağınızı bilmiyorsanız otomatik arama portu, hızı, el sıkışmayı ve RTS'yi dener. Asla yayın yapmaz. Telsiz hata penceresinden de başlar.
- **Split**: «Telsiz» veya «Taklit». ExpertSDR split'i kendiliğinden yeniden açarsa NBMODES onu tekrar kapatır.
- **Transverter kaydırmaları**: **Ayarlar › Frekanslar** içinde, her bant için ayrı RX ve TX kaydırmalarıyla (*Offset TX* sütunu; boş = RX ile aynı).
- Bir bant **telsiz tarafından reddedilirse** (örneğin yalnızca HF olan bir telsizde 144 MHz), hemen bir uyarı görünür ve frekans düzenlenebilir kalır.
- **Tek tük CI-V hataları** (IC-7300 ve benzerleri): Hamlib kontrolü kapatmadan önce üç kez dener. Öneri: *CI-V Transceive* kapalı ve aynı CI-V portunda başka program yok.
- **Telsiz gücü**: **☰ › Araçlar › Radio power** (telsiz gücü) telsizi JTDX'teki gibi açıp kapatır (*Ayarlar › Telsiz* içinde iki kutu).
- **Taklit** (Fake It) split ile başka bir kullanımdan kalan VFO B artık gönderme frekansı olarak alınmaz.
- **Yanıt vermeyen telsiz** (1.11.0'dan itibaren): kırmızı «Telsiz Kontrol Hatası» kutusunda **Ayarlar**, **CAT ayarlarını bul…** ve **Ayrıntılar** (son Hamlib mesajları) bağlantıları vardır. Telsiz 45 saniyedir yanıt vermiyorsa (bağlantı, portunun sürücüsünde takılmıştır) bir uyarı telsizin USB kablosunu birkaç saniye çıkarmanızı (veya telsizi kapatıp açmanızı) söyler; NBMODES her 5 s'de bir, ilk dakikadan sonra her 30 s'de bir kendiliğinden yeniden bağlanır ve siz yeniden etkinleştirene kadar yayın kapalı kalır.
- **TCI** (1.11.0'dan itibaren): SDR programı bağlantı açıkken yanıt vermeyi keserse NBMODES 10 saniye sonra RX sesini yeniden ister ve 20 saniye boyunca hiçbir yaşam belirtisi yoksa bağlantıyı kapatıp her 5 saniyede bir kendiliğinden yeniden bağlanır; yayın sırasında asla. «TCI connection lost» («TCI bağlantısı koptu») kutusu bunu bildirir; bağlantı geri gelene kadar hiçbir şey gönderilmez.
- **Kapanış ve takılı kopya**: kapanırken NBMODES telsizi en fazla 10 saniye bekler. Bir sonraki başlatmada önceki bir kopya hâlâ takılıysa **Close the stuck copy and start normally** (takılı kopyayı kapat ve normal başlat) düğmesi onu kapatır.

### Aynı telsizde birden fazla program

NBMODES diğer programlar için bir **rigctld sunucusu** (127.0.0.1:4532) ve bir **TCI sunucusu** (ws://127.0.0.1:41001) sunar: **Araçlar › Diğer programlar için sunucular**. Bu bir port bölücüden daha iyidir: NBMODES kendi CAT portunda başka bir programa ait yanıtlar görürse bunu Durum kartında söyler («CAT: missing replies»).

**Aynı telsizde iki NBMODES: yalnızca dinleme** (1.11.0'dan itibaren). Aynı telsizle ikinci bir NBMODES açarsanız (aynı COM portu veya aynı TCI adresi, portu ve alıcısı), «Radio already in use» («telsiz zaten kullanımda») kutusu görünür ve ikinci kopya **CAT olmadan, yalnızca dinleme** modunda başlar: sesi alır (TCI sesle onu bile almaz), telsizi kontrol etmez ve yayın yapmaz; TX Etkinleştir, Tune ve CQ gridir. Ayarlarınız değişmez: telsizi buradan kontrol etmek için diğer NBMODES'u kapatın ve bunu yeniden başlatın. Telsizi zaten paylaşan rigctld, Omni-Rig, DX Lab, HRD ve FLRig için geçerli değildir; aynı TCI telsizinin RX1 ve RX2'si birbirini engellemez.

## Ses

WSJT-X'teki gibi. Ayrıca Durum kartında bir giriş seviyesi göstergesi vardır ve ses yokluğunu bildirir. **Vol RX** ve **Vol TX** seviyeleri büyük düğmeler satırındadır; dB değeri elle yazılabilir. **Vol RX**, **Vol TX**, AGC ve güç, fare tekerleğiyle yalnızca kaydırıcıya tıkladıktan sonra değişir.

## Genel: oto sıra

- **TX watchdog**: müdahale olmadan geçen yayın dakikaları; sonunda TX durur. Aynı değer ana pencerede de vardır.
- **Yanıtsız tekrar** ve **sonra CQ**: aynı mesaj yanıtsız kaç kez gönderildikten sonra oto sıranın vazgeçeceği (varsayılan 4, 0 = asla). *sonra CQ* kapalıyken (varsayılan) yayın durur (TX Etkinleştir kapanır, DX çağrısı kalır); *sonra CQ* açıkken DX silinir ve program CQ'ya döner. *Oto Sıra* açıkken geçerlidir; Multi Answer, Fox/Hound ve yarışmalarda geçerli değildir.
- **MS: şu süreden sonra vazgeç**: meteor scatter rastgele QSO'larında (MSK144, FSK441, JTMS, ISCAT, JT6M), Auto açıkken, çağırdığınız istasyondan kaç dakika ping gelmezse programın CQ'ya döneceği (varsayılan 10, 0 = asla).
- **Allow TX on the same frequency as the DX** («DX ile aynı frekansta TX'e izin ver»; **Davranış** kutusu, varsayılan olarak açık): FT8/FT4'te DX'i kendi frekansında çağırırsanız ve o başkasına yanıt verirse TX devam eder. Kapalıyken TX, WSJT-X ve JTDX'teki gibi durur. Fox/Hound, yarışmalar, Av W&P+ ve Multi Answer durdurmayı korur.
- **Log filtreleme** (istasyon verilerinin altında): «Mevcut çağrı işaretini kullan» ve «Logu tarih/saatten itibaren filtrele». Yalnızca doğru QSO'ların «daha önce çalışılan» sayılmasını sağlar.

## Log ve LoTW

LoTW kullanıcıları: bir çağrı işareti N günden daha kısa süre önce **veya** seçilen bir tarihten sonra yükleme yaptıysa LoTW kullanıcısı sayılır. Satır sonundaki LoTW işareti **Görünüm › Görünüm** içinde açılır.

# Kod çözme

## Üç adımda FT8 ve FT4

NBMODES her FT8 periyodunu üç anda çözer:

1. güçlü sinyalleri hemen görmek için yaklaşık 11,8 ve 13,5 s'de **erken çözümler**;
2. oto sırayı yöneten, yaklaşık 14,7 s'de **son çözüm**;
3. **geç aşama** (*Kod Çöz › FT8/FT4 geç aşama*): sonraki periyotta, ayrı bir süreçte, aynı ses beta8 kod çözücü ve MSHV tarafından yeniden okunur. Böyle bulunan satırların açıklama sütununda **(L)** vardır ve yanlış çözümlere karşı bir filtreden geçerler (biçim, ALLCALL7/CALL3, son bir saatte duyulan çağrı işaretleri).

Geç aşama **otomatiktir**: son çözüm geç gelirse veya PC sınırdaysa kendini kapatır, zamanında olunca yeniden açılır. Logdaki `FASE TARDIVA` satırları ne yaptığını anlatır. Testlerde FT8'de yaklaşık %4 daha fazla satır verdi.

Geç satırlara diğerleri gibi tıklanabilir. Geç bir satır size bir yanıtsa ve periyodun başından itibaren **3 saniye içinde** gelirse (FT4'te 1,8 s), Multi Answer bu periyotta hemen yanıt verir.

## Yavaş PC'ler: aday listesini seyreltme

Kod çözme yetişemezse NBMODES onu adım adım hafifletir (**Kod Çöz › PC gücü**):

1. önce FT8 adaylarını satır kaybetmeden %60, %40 ve %25'e indirir;
2. sonra yalnızca hâlâ gerekirse hassasiyeti ve döngüleri düşürür.

**Aday listesini seyreltme (FT8): Otomatik** ile her şeyi kendisi yapar; sabitleyebilir veya kapatabilirsiniz de. Logdaki `NBM decode load level` satırları hangi adımda olduğunuzu söyler.

## Kayma (144 MHz'den itibaren)

VHF ve üstü bantlarda, DX (veya RX frekansınıza yakın bir sinyal) çözülemediğinde NBMODES ±5 Hz/s'ye kadar (Kod Çöz sekmesinde ±2 ile ±6 arasında ayarlanabilir) **doğrusal bir kayma** arar, düzeltir ve yeniden dener. Böyle kurtarılan satırlar **d** ile biter. IZ6NNH'nin MadModem yöntemi.

## A priori (AP) çözümler ve a priori filtresi

A priori çözümler (a1…a9, q1…q3 ile işaretli) en zayıf olanlardır ama hata riski en yüksek olanlar da onlardır. **A priori filtresi** (**Görünüm › A priori karşılaştırması**):

- eşikten zayıf AP çözümlerini (varsayılan −22 dB) bekletir ve yalnızca ALL.TXT'ye yazar;
- gönderici son 5 dakikada PSK Reporter'da etkinse **[PSK]**, aynı mesaj sonraki bir periyotta geri gelirse **[BIS]** işaretiyle gösterir;
- QSO yaptığınız istasyondan size gelen mesajları **her zaman hemen gösterir**.

50 MHz ve üstünde filtre varsayılan olarak kapalıdır («50 MHz ve üstünde de» kutusu). Karşılaştırma penceresi istatistikleri gösterir ve bekletilen satırları elle göstermenize (**[MAN]** işareti, asla oto sıraya geçmez) veya oturum boyunca bir göndericiye güvenmenize izin verir.

### Adım adım nasıl çalışır

Bir FT8 veya FT4 mesajı 77 bittir: ilk çağrı işareti için 29, ikincisi için 29, geri kalanı (rapor, lokatör, RR73 ve mesaj türü) için 19. Gönderen 14 denetim biti ve 83 düzeltme biti ekler: toplam 174. Çözücü şöyle çalışır:

1. Önce yardım almadan dener. Başarırsa satır etiketsiz çıkar.
2. Başaramazsa mesajın bir bölümünü, örneğin iki çağrı işaretini, kusursuz alınmış gibi varsayar ve yalnızca kalanını arar.
3. Sonucu denetler: sinyale ve 14 denetim bitine uymalıdır. Uymazsa hiçbir şey çıkmaz. Denetim yine de yanılabilir: 16.384 denemeden biri rastlantıyla geçer ve deneme sayısı çoktur. Yanlış satırlar buradan gelir.
4. Denetim geçilirse satır, kullanılan yardımın etiketiyle çıkar.

| AP | Varsayılan bitler | Okunacak bitler |
|---|---|---|
| **a1**, **a2** | 32 | 45 |
| **a3** | 61 | 16 |
| **a4**, **a5**, **a6** | 77 | yok: yalnızca o mesajın orada olup olmadığını denetler |

WSJT-X yazarlarına göre AP 4 dB'ye kadar kazandırır, yanlış çözümler biraz artar. **a7** ve **a8** başka türlü çalışır: sinyali tam mesajlardan oluşan bir listeyle karşılaştırır ve en benzerini tutar.

### QSO'nun her anında denediği yardımlar

Seçili mesaja (Tx1…Tx6) bağlıdır, çünkü çözücü beklenen yanıtı ondan anlar:

| Seçili mesaj | FT8, multithread | FT8, WSJT-X | FT4 |
|---|---|---|---|
| Tx6 (CQ) | a1, a2, a3 | a1, a2 | a1, a2 |
| Tx1, Tx2 | a1, a3 | a2, a3 | a2, a3 |
| Tx3 | a3, a4, a5, a6 | a3, a4, a5, a6 | a3, a6 |
| Tx4 | a2, a3, a4, a5, a6 | a3, a4, a5, a6 | a3, a6 |
| Tx5 (73) | a1, a2 | a1, a2, a3 | a1, a2, a3 |

a3, a4, a5 ve a6 için DX çağrı işareti kendi kutusunda olmalıdır. a7, a8 ve a9'un kendi kuralları vardır; etiket tablosunda yazılıdır.

### AP ne zaman yardım edemez

- **DX kutusu boş veya yanlış.** Boşsa a3…a6 denenmez. Yanlışsa çözücü yanlış istasyonu arar ve yanlış bir satır tam o çağrı işaretini taşır. QSO bitince kutuyu temizleyin.
- **Frekansınızdan uzakta.** a3…a6 yalnızca RX frekansınızın yakınında aranır (FT8'de TX de): DX yer değiştirdiyse siz de değiştirin.
- **AP'yi etkinleştir kapalı** veya bileşik çağrı işaretleri: WSJT-X çözücüsünde bazı yardımlar denenmez.

### Bir AP satırı nasıl değerlendirilir

Varsayılan bölüme değil, **okunan** bölüme bakın: «IC8TEM K1ABC R-15 a3» satırında çözücü yalnızca «R-15» okudu. İstasyon zaten benzer frekans ve DT ile oradaysa ve mesaj QSO'nun o anında beklediğiniz mesajsa güvenin. Hiç duyulmamış bir çağrı işaretinden, ülkeye uymayan bir lokatörden veya tuhaf bir DT'den kuşkulanın. Kararsızsanız bir periyot daha bekleyin: gerçek mesaj genellikle yinelenir, yanlış olan neredeyse hiç.

### Her etiket ne anlama gelir

Etiket, **kod çözücünün neyi bilinen kabul ettiğini** söyler: mesajın o kısmını sinyalden okumamış, varsaymıştır. Geri kalanını («???») gerçekten okumuştur. Ne kadar çok kısım bilinen kabul edilirse o kadar çok zayıf sinyal çıkar, ama satırın yanlış olması da o kadar kolaylaşır.

FT8'de iki kod çözücü çalışır: **çok iş parçacıklı** olan (varsayılan, JTDX'ten gelir) ve **WSJT-X** kod çözücüsü (çok iş parçacıklı kapalıyken). Aynı şeyleri ararlar; birkaç fark tabloda yazılıdır. Örneklerde siz IC8TEM'siniz ve DX çağrısı kutusunda K1ABC var (lokatör FN42).

| Etiket | Neyi bilinen kabul eder | Ne zaman görünür | Ne kadar güvenilir, örnek |
|---|---|---|---|
| **a1** | «CQ ??? ???»: yalnızca bunun bir CQ olduğunu (yarışmalarda «CQ TEST», «CQ FD», «CQ RU», «CQ WW») | CQ çağırırken veya QSO'da değilken, ve 73'ünüzden sonra; çok iş parçacıklıyla bir DX'i çağırırken veya DX'e rapor gönderirken de | oldukça: çağrı işareti ve lokatör sinyalden okunur; hiç duymadığınız bir çağrı işaretini kontrol edin. `CQ K1ABC FN42 a1` |
| **a2** | «IC8TEM ??? ???»: başta sizin çağrı işaretiniz | çok iş parçacıklıyla yalnızca bir yayınınızdan sonraki 2 dakika içinde; WSJT-X ile CQ çağırırken, bir DX'i çağırırken, rapor veya 73 gönderirken | oldukça: biri sizi çağırıyor, ama o istasyonun çağrı işareti zayıf bir sinyalden okundu: kontrol edin. `IC8TEM K1ABC FN42 a2` |
| **a3** | «IC8TEM K1ABC ???»: sizin ve DX'in çağrı işareti | QSO sırasında, DX çağrısı kutusunda normal bir çağrı işareti (garip `/` olmadan) varken, yalnızca RX veya TX frekansınıza yakın: HF'de 5 Hz, 6 ve 4 m'de 15 Hz, 144 MHz ve üstünde 50 Hz içinde (WSJT-X ile her zaman 50 Hz) | iyi: okunacak yalnızca rapor, R veya lokatör kalır. `IC8TEM K1ABC R-15 a3` |
| **a4** | tüm mesaj «IC8TEM K1ABC RRR» | R ve raporu (Tx3) veya RRR/RR73'ü (Tx4) gönderdikten sonra, RX veya TX'e a3 ile aynı uzaklıkta | kod çözücü yalnızca bu mesajın orada olup olmadığına bakar: genellikle doğrudur, ama çok zayıf bir sinyalde sahte olabilir. `IC8TEM K1ABC RRR a4` |
| **a5** | tüm mesaj «IC8TEM K1ABC 73» | a4 gibi | a4 gibi. `IC8TEM K1ABC 73 a5` |
| **a6** | tüm mesaj «IC8TEM K1ABC RR73» | a4 gibi | a4 gibi. `IC8TEM K1ABC RR73 a6` |
| **a7** | 30 s önce çözülmüş bir satırın iki çağrı işareti (aynı periyot, tek veya çift), aynı frekansta ve aynı DT'de. Kod çözücü olası tüm devamları dener (rapor, R ve rapor, RRR, RR73, 73, lokatör) ve en netini tutar; önceki satır bir CQ idiyse yalnızca aynı CQ'yu dener. Yalnızca sizin QSO'nuz için değil, tüm istasyonlar için geçerlidir | yalnızca FT8. Genellikle geç aşamadan (MSHV kod çözücüsü), «a7 (L)» olarak, AP kapalıyken bile; ana kod çözücüde yalnızca çok iş parçacıklı kapalıyken, AP açıkken ve Fox/Hound dışında | orta: istasyon durduysa veya frekans değiştirdiyse önceki satırın bir «hayaleti» olabilir. A priori filtresi için bir a7 başka bir a7'yi doğrulamaz. `IK0NHT K1ABC RR73 a7` |
| **a8** | siz ve DX arasındaki tam mesajların bir listesi: tek başına veya raporla (−30 ile +30 arası) «IC8TEM K1ABC», R ve rapor, RRR, RR73, 73 veya lokatör, ve «CQ K1ABC FN42» | yalnızca FT8, yalnızca RX frekansınızda (±5 Hz), kutularda DX'in çağrı işareti **ve** lokatörü varken, AP açıkken, Fox/Hound dışında ve yalnızca o periyotta RX frekansınızın 3 Hz yakınında hiç satır çıkmadıysa | kod çözücü listeden sinyale en çok benzeyen mesajı seçer. Zor bir QSO'yu bitirmeye yarar; «?» ile pek güvenli değildir. `IC8TEM K1ABC R-18 a8` |
| **a9** | çok iş parçacıklı kod çözücünün diğer yardımları: izlediğiniz DX'in lokatörüyle CQ'su («CQ K1ABC FN42»), herhangi birine RR73 ve 73'leri («??? K1ABC RR73»), birleşik çağrı işaretiyle de; QSO'nuzun RX frekansınıza yakın beklenen mesajları; Hound yardımları. Ayrıca AP türü 9 veya üstü olan geniş bant (MSHV) satırları | FT8, çok iş parçacıklı kod çözücü | en az güvenilir: yanıt vermeden önce her zaman kontrol edin. `W1XYZ K1ABC RR73 a9` |
| **aN d** | aN gibi (örneğin «a3 d»): kayma düzeltmesiyle kurtarılan ve o a priori yardımıyla bulunan satır | FT8, kayma kurtarma (144 MHz'den itibaren), AP açık | aN kodu gibi; a priori filtresi onu diğer AP satırları gibi bekletir. `IC8TEM K1ABC -15 a3 d` |

Q65'te etiket **q** ile başlar:

| Etiket | Neyi bilinen kabul eder | Ne kadar güvenilir, örnek |
|---|---|---|
| **q0** | hiçbir şeyi: normal çözüm, a priori değil | etiketsiz bir satır gibi. `CQ K1ABC FN42 q0` |
| **q1** | «CQ ??? ???» | a1 gibi. `CQ K1ABC FN42 q1` |
| **q2** | «IC8TEM ??? ???» | a2 gibi. `IC8TEM K1ABC FN42 q2` |
| **q3** | «IC8TEM K1ABC ???» veya siz ve DX arasındaki tam mesajların listesi, a8 gibi | a3 veya a8 gibi. `IC8TEM K1ABC -21 q3` |
| **q4** | «IC8TEM K1ABC RRR», R ve raporu gönderdikten sonra | a4 gibi (seyrek) |
| **q5** | q3 listesi, sinyalin kaymasını da arayarak | a8 gibi (seyrek) |

Q65 etiketinden sonraki rakam, ortalamayla toplanan periyotları sayar («q32» = 2 periyot üzerinden q3). Sondaki «#», istasyonun (Q65 pile-up modunda) karşı tarafının son yayınını aldığını bildirdiği anlamına gelir. A priori filtresi q1…q5'i a1…a9 gibi ele alır; q0'ı değil.

Aynı sütundaki diğer işaretler:

- **?** mesajdan sonra, gri metin: düşük kaliteli AP çözümü (veya hassas motorun bulduğu). Seçilen mesajla benzerlik zayıf olduğunda bir a8 bunu alır. Bir a7'de asla olmaz.
- **(L)**: satır geç aşamadan gelir; bir etiketin ardından gelebilir («a7 (L)»). Tek başına bir a priori yardımı değildir.
- **d**: kayma düzeltmesiyle kurtarılan satır (bkz. «Kayma (144 MHz'den itibaren)»). Bir a priori yardımıyla bulunduysa kod «d»'den önce gelir («a3 d», tabloya bakın) ve a priori filtresi onu diğer AP satırları gibi bekletir.

Diğer modlarda: **FT4**'te yalnızca a1, a2, a3 ve a6 vardır (a3 ve a6 yalnızca RX frekansınızın 50 Hz yakınında, Fox/Hound'da AP yok); **FST4**'te a1, a2, a3 ve a6 vardır; **JT65**'te AP ile «aN» vardır, ortalama kullandığında bir rakam fazlasıyla. Hound'da ve yarışmalarda a1…a6'nın içeriği biraz değişir (örneğin a1 = «CQ TEST ???») ve çok iş parçacıklı kod çözücü Hound'da AP çözümlerinin çoğunu a9 olarak işaretler.

## Gürültü ve parazit

- **NB2** (FT8, «ile ve olmadan»): noise blanker ile bir geçiş ve onsuz bir geçiş.
- **AGC −60 dB**: telsiz AGC'nin CAT ile değiştirilmesine izin vermiyorsa, banda göre ayarlanabilen bir yazılım RX zayıflatması vardır.

# Renkler, bildirimler ve filtreler

## Satır renkleri

Renkler JTDX'teki gibidir: **renk her zaman satırın tamamına uygulanır**.

- **Metin** mesaj türünü söyler: CQ siyah, size gelen mesajlar kırmızı ve kalın, DX'inizin başkalarıyla satırları gri.
- **Arka plan** neyin yeni olduğunu söyler: DXCC, grid, önek, çağrı işareti, ayrıca «bantta» veya «bant grubunda».
- **Daha önce çalışılanlar**: üstü çizili.
- Renkler, raporlar, RRR ve RR73 dahil tüm satırlarda kullanılır.

Öncelik sırası ve renkler **Ayarlar › Renkler** içinde tüm bantlar için veya gruplara göre (HF, VHF, UHF, Up) değiştirilir.

### Koyu tema: gri satırlar ve kalın satırlar

Koyu temalarda normal metin neredeyse beyazdır, bu yüzden gri ve kalın yazı açık temaya göre daha çok göze çarpar. Bunlar hata değildir: satırın ne olduğunu söyler.

- **Gri** («diğer standart mesajlar» rengi, koyu temada varsayılan #9eb3a9, Ayarlar › Bildirimler'den değiştirilir):
  - **DX'in** (DX alanındaki çağrı işareti) başka bir istasyonla QSO yapıyor: satırları griye döner, meşgul olduğunu ve tıklanmayacağını görürsün;
  - **«her satırı renklendir»** açıkken, CQ veya 73 olmayan, başkaları arasındaki QSO'ların tüm satırları (raporlar, R-xx, RR73);
  - **belirsiz çözümlemeler** (a priori «?» ile), «belirsiz» renginde.
- **Kalın**:
  - **sana** gelen mesajlar (önce senin çağrı işaretin), «benim çağrı işaretim» renginde (koyu temada açık yeşil, açık temada koyu kırmızı), JTDX'teki gibi;
  - **yenilik** getiren satırlar (yeni DXCC, kare, önek veya çağrı işareti): satırın tamamı yeniliğin renginde arka plan alır.

CQ ve 73 satırları «CQ» metin rengindedir (koyu temada neredeyse beyaz, açık temada siyah) ve varsa yeniliğin arka planını alır.


## Bant grubuna göre çalışılan

Filtreler kartında **«Çalışılan = tüm bant grubu»**: grubun bir bandında çalışılan çağrı işareti (HF 1,8–28 MHz veya 50 MHz ve üstü) hepsinde çalışılmış sayılır. 50 MHz ve üstünde bantta yeni bir DXCC veya grid yine çalışılacak olarak kalır.

## Bildirimler

**Ayarlar › Bildirimler** JTDX'in dört öğesini içerir: diğer standart mesajlar, RR73/73, ters metin ve arka plan ve **işaretler** (kırmızı/mavi, AP karakterini gizle). **Sesli uyarılar** bilerek kapalıdır.

## Filtreler

- **Araçlar › Filtreler: DXCC, gridler, kıtalar…**: düğme olarak kıtalar, gösterilecek veya gizlenecek DXCC'ler ve gridler, «yalnızca yeniler» ve **kıtamı gizle** düğmesi (JTDX'teki gibi çağrı işaretinizden alınır). Filtrelenen satırlar ALL.TXT'de kalır; **size gelen satırlar her zaman geçer**.
- **Mesaj filtreleri** (JTDX'teki gibi): serbest metni, yarışma ve telemetri mesajlarını gizler.
- **Yalnızca LoTW istasyonları** ve **LoTW kullanmayan istasyonları gizle**.
- **UDP filtreleri**: JTAlert, GridTracker ve benzerlerine daha az satır gönderebilirsiniz. *Ayarlar › Raporlama* içinde iki kutu vardır («?» taşıyan belirsiz çözümleri gönderme; yalnızca CQ'ları ve size gelen mesajları gönder), ikisi de varsayılan olarak kapalıdır. 1.19.0'dan beri filtrelerin gizlediği satırlar da gönderilir.
- **Bypass** (Bant Aktivitesi başlığı): bir anlığına her şeyi gösterir; Filtreler ve CQ/73 ile asla aynı anda açık olmaz.
- JTDX'teki gibi **Highlight callsigns, grids and countries** (çağrı işaretlerini, gridleri ve ülkeleri vurgula): aradığınız satırlar sizin renginizde italik büyük harflerle gösterilir, hiçbir şey gizlenmez.
- Sizi çağıran her görünümde her zaman **kırmızıdır** (kırmızı arka plan, siyah metin).
- **☰ › Kod Çöz › Lines to show › Hide partially transmitted messages** (gösterilecek satırlar › kısmen gönderilmiş mesajları gizle; 1.11.0'dan itibaren, JTDX'teki gibi): yayının başından itibaren 2 saniye içinde mesajı değiştirirseniz yarım gönderilen mesajın satırının yerini yenisi alır.

# QSO yapmak

## Çift tıklama ve ilk mesaj

Bir çözüme **çift tıklama** QSO'yu hazırlar. **Tx1** (çağrı işaretleri ve lokatör) ile veya doğrudan **raporla** (Tx2) başlamayı seçebilirsiniz. Bir satıra **sağ tıklayarak** yalnızca o QSO için «Lokatörle çağır (Tx1)» veya «Raporla çağır (Tx2)» seçersiniz.

Birleşik veya standart dışı çağrı işaretlerinde Tx1 gereklidir. Fox/Hound'da çift tıklama karar verir; Multi Answer açıkken çift tıklama istasyonu kuyruğa ekler.

## Oto sıra

- WSJT-X'teki gibi çalışır, artı JTDX kuralı: çağırdığınız istasyon yanıt vermez ve son 2 dakikada çağırdığınız bir istasyon yanıt verirse oto sıra **onu izler** (logda `W2` satırları). Slotlu Multi Answer'da geçerli değildir.
- Çok geçse TX başlamaz: FT8'de periyodun başından itibaren 4,5 s içinde, FT4'te 1,8 s içinde. Bunun ötesinde kesilmiş mesaj artık çözülemez.
- QSO WSJT-X'teki gibi loglanır. Multi Answer ile aynı çağrı işareti 10 dakika içinde iki kez loglanmaz.
- **Tx CQ**: yanındaki CQ frekansı yalnızca **Tx CQ** açıkken yazılabilir. Kısa listenin dışındaki birleşik bir çağrı işaretiyle **Tx CQ** gridir; 1.11.0'dan itibaren hemen gri olur, Ayarlar'ı kapattığınızda veya alt profili değiştirdiğinizde de.

## Aranan ve DXpedition

**Aksesuarlar › FT8/FT4 › Aranan (W&P) ve DXpedition listeleri…**: çağrı işaretleri, önekler (`*` ile), DXCC varlıkları ve lokatörler. Eşleşen satırlar kendi rengini alır. Aranan bir istasyonla QSO logladığınızda listeden kendiliğinden çıkar. Fox, Hound, SuperFox ve SuperHound **☰ › Automation › DXpedition (Fox/Hound)** içinde seçilir (*Kod Çöz › Mod* içinde de); kırmızı bir düğme durumu gösterir. FT8'den çıkınca Fox ve Hound, TX Etkinleştir ile birlikte kapanır.

# Multi Answer

**Multi Answer** (LZ2HV'nin MSHV'sinden) birden fazla istasyona yanıt verir: birbiri ardına veya WSJT-X Fox'u gibi **eşzamanlı slotlarda** birlikte. **Aksesuarlar › FT8/FT4 › Multi Answer** veya **☰ › Automation › Multi Answer** ile açılır; seçenekler **Multi Answer seçenekleri…** içindedir. 1.19.0'dan beri NBMODES başladığında her zaman kapalıdır.

## Kuyruk

Sizi çağıran istasyonlar şöyle sıralanan bir kuyruğa girer:

1. **«Şimdi yanıtla»** olan istasyonlar (bir satıra sağ tıklama);
2. **QSO'nun ortasındaki** istasyonlar (size zaten R+rapor veya RRR göndermiş olanlar);
3. ardından seçiminize göre: yenilikler (DXCC, grid), en uzak, en güçlü veya geliş sırası.

Zaten çalışılan istasyonlar atlanır. Satıra çift tıklama = kuyruğa ekle; Ctrl+tıklama = çıkar. Sizi çağırmayan bir istasyona tıklarsanız QSO Tx1'den başlar.

## Eşzamanlı slotlar ve birleşik mesajlar

- Birden fazla slotla sinyaller Fox'taki gibi 60 Hz arayla toplanır. İki istasyona yalnızca standart çağrı işaretleriyle **SMSG** birleşik mesajıyla («C1 RR73; C2 <BEN> rapor») birlikte yanıt verilir.
- Birleşik veya standart dışı çağrı işaretleri WSJT-X'teki gibi **< >** arasında gönderilir.
- QSO sayısı slotlardan azsa **boş bir slot CQ çağırır** (MSHV'deki gibi).
- Slot ve kuyruk işaretleri spektrumda görünür.

## Sınırlar ve kilit açma

Kilit açılmadan birden fazla slota yalnızca HF'de standart frekanslardan 4 kHz'den uzakta izin verilir. VHF'de (≥ 50 MHz), standart frekansların yakınında ve FT8 Activity ile **1 slot** vardır. **Kilidi aç** kutusu (MSHV-IC8TEM'deki gibi) bu sınırları kaldırır: dikkatli kullanın.

## Geç aşama ve Multi Answer

- Geç aşamanın 3 s içinde bulduğu bir çağrıya, kuyruk boşsa aynı periyotta hemen yanıt verilir.
- Geçmiş periyotların yavaş çözümleri **her zaman** sonraki periyot için **kuyruğa gider**.
- Multi Answer yalnızca TX'i Durdur, watchdog veya bir hata ile durur. Her seçim logdadır (`MULTI ANSWER` satırları).

# Av W&P+

**Av W&P+** (WSJT-Z çatallarından) ilginç istasyonları arar ve onları kendisi çağırır. QSO kartındaki **Av W&P+** düğmesiyle açılır (**☰ › Automation** içinde de); ⚙ düğmesi seçenekleri açar.

- **Öncelik kuyruğu**: satıra Ctrl+çift tıklama (satır sonunda ▶ n).
- **Sonrakinin seçimi**: yeni DXCC, grid veya bant; SNR, LoTW, kıta («kıtamın dışında») veya «en uzak» ile; önce sizi PSK Reporter'da duyanlar (📶).
- **Pounce**: bir istasyona en çok 8 çağrı, sonra devam eder; bantta asla aynı istasyona iki kez.
- **Oto CQ**, **Oto Yanıt** (CQ'nuza yanıt veren kuyruktan hemen sonra gelir), dönüşümlü çalışma, QSO sınırı, TX'siz dinleme, hızlı RR73, hareketsizlikte durma.

Av ve Multi Answer **birlikte çalışmaz**: birini açmak diğerini kapatır. FT8 Activity de Av'ı kapatır. Her seçim logdadır (`CACCIA` satırları).

# Çarşamba FT8 Activity

**ft8activity.it** akşamı için: **Aksesuarlar › FT8/FT4 › Wednesday FT8 Activity**.

- Açarken **akşamın başlangıç saatini** seçin: daha önceki QSO'lar daha önce çalışılmış sayılmaz. Log değiştirilmez.
- Yalnızca bir slot, SMSG yok. Skor tablosu QSO'ları, çarpanları (4 karakterli gridler) ve puanı sayar.
- Açıldığında NBMODES **CALL3.TXT**'yi kontrol eder ve tüm güncellemeleri (LoTW, CALL3, G7VRD'den eksik lokatörler) bir özetle başlatır.
- **Gün ve saat** (*FT8 Activity seçenekleri…*): her zaman önerilen **çarşamba 17:00–21:00 UTC**'dir ve bu aynı zamanda varsayılan ayardır; başka günler ve saatler de seçilebilir, her zaman UTC olarak. Başlangıçta açıksa ama seçilen gün değilse o gün kapalı kalır ve bir sonraki sefer kendiliğinden geri gelir.
- **Gönderilecek ADIF özeti**: bitiş saatinde «Gönderilecek günlüğün ADIF özetini istiyor musun?» sorusuyla akşamın özeti görünür; aynı soru programın kapanış penceresinde bir onay kutusudur. Evet derseniz nereye kaydedileceğini seçersiniz (`FT8Activity_<date>_<call>.adi`) ve dosya açılır. «FT8 Activity bitiş saatinde kendiliğinden dursun» ile skor tablosu da durur.
- **QSO lokatörü**: etkinlik açıkken loglanan lokatör kaynakların bu sırayla karşılaştırılmasından gelir: çözümler, ON4KST sohbeti (bağlıysanız), PSK Reporter, DM4X cluster. Daha alt sıradaki bir kaynak 6 karakterli lokatörü yalnızca aynı kare içinde inceltebilir. Karşılaştırma ayrıntılı logdadır («FT8 Activity, locatore» satırları).

# Meteor scatter

## MSK144

- **Banda göre T/R periyodu**: 2 m'de 30 s, 6 ve 4 m'de 15 s (ayarlanabilir). **Sh** kısa mesajları varsayılan olarak kapalıdır. **F Tol** varsayılan olarak en yüksektedir (500 Hz).
- **Tüm pingler**: MSHV'deki gibi her ping kendi SNR'siyle.
- **MSK144 çözücüleri** (*Kod Çöz › MSK144 çözücüleri*): **Otomatik** (varsayılan), yavaş PC'lerde de her zaman WSJT-X ve MSHV'yi birlikte kullanır; WSJT-X + MSHV, yalnızca WSJT-X veya yalnızca MSHV de seçilebilir. İkisiyle birlikte, her ikisi de bulursa satırlar **(W)**, **(M)** veya **(WM)** ile işaretlenir. MSHV dB değerleri WSJT-X ölçeğine çevrilir.
- **WAV dosyaları**: «Çözülenleri kaydet» ile tüm periyot değil, çözülen her ping için kısa bir WAV (0,5 s önce ve 1,5 s sonra).
- **ZAP ve NB2**: pinglere dokunmadan sabit taşıyıcıları ve kısa darbeleri kaldırır.
- MS modlarında **AGC kapalı olmalıdır**: NBMODES bir pencereyle sorar ve mümkünse CAT ile kapatır.

## MS ekranı

Meteor scatter modlarında (WSJT-X Fast Graph yerine) **MS ekranı** açılır:

- şelale ve güç eğrisiyle pinge yakınlaştırma ve tüm periyot;
- çözümlerde kırmızı çizgiler ve çözülmemiş olanlar dahil **periyodun tüm pinglerinin listesi** («—» olan gri satır): çözülmemiş bir pinge **çift tıklama** = onu çöz, sağ tıklama = dar veya çift pencere;
- listenin altında **oturum istatistikleri**: pingli periyotlar, bulunan ve çözülen pingler (%), satırlar, ortalama ve en uzun süre, en iyi sinyal;
- bir pinge **sol tıklama** = dar çözme, **sağ tıklama** = daha geniş çözme, her zaman en yüksek derinlikte;
- **Oto (sinir ağı)** kutusu: küçük bir ağ meteorları, uçakları, kıvılcımları ve taşıyıcıları tanır ve CPU'nun küçük bir kısmıyla yeniden çözülecek bölgeleri kendisi seçer.

1.11.0'dan itibaren MS ekranı penceresi üçte bir daha küçüktür, yazı boyutu aynıdır.

## FSK441, JTMS, ISCAT, JT6M, FSK315 ve MSKMS

Bu modlar alışta ve yayında NBMODES içindeki **MSHV çözücülerini ve üreteçlerini** kullanır. Mod MS ekranında seçilir. Satırlar mod adıyla Bant Aktivitesi'ne ve ALL.TXT'ye gider. MSHV çözücüsü zaten tüm pingleri gösterir. FSK441'de ikinci çözücü **(N)** de çalışır (1.18.0'dan beri varsayılan olarak açık); 1.19.0'dan beri, onun bulduğu ve size gelen tam bir satır, iki çağrı işareti de doğruysa QSO'yu ilerletir.

## Sıcak noktalar

MS modu satırlarında MSHV'deki gibi **sıcak nokta açıları** A ve B (doğrudan azimut ± δ, AMS tablosu) görünür.

## MSHV'deki gibi makrolar

MSHV'deki gibi Tx1–Tx7 makroları (MSK144, FT8, FT4, Q65 ve JT65 için de) Ayarlar'ın **Tx Makrolar** sekmesindedir; **☰ › Araçlar › MS macros (as MSHV)…** (MS makroları, MSHV gibi) o sekmeyi açar. Varsayılan makrolar öncekiyle aynı mesajları verir.

# EME

- **Q65 Pile-up** (*Kod Çöz › Q65 Pile-up (EME DXpedition)*): Q65 kartında çağıranların listesi, tıklama = çağır, # = sizi aldı, çoklu FTOL.
- **EME penceresi…** (*Aksesuarlar › EME*): sizin ve DX için Ay azimutu ve yüksekliğiyle VHF+ spot tablosu, Dgrd ve Ay ikisi için de görünür olduğunda ✓ işareti. Çift tıklama = DX çağrısı.
- **EME sohbetini aç (emechat.com)**: harici tarayıcıda (Edge) açılır. Edge veya WebView2 sorun çıkarırsa **Edge / WebView2'yi onar…** kullanın.
- **EME gürültü sıcaklıkları…**: Dgrd hesabında kullanılan, banda göre alıcı gürültü sıcaklığı.

# VHF: tropo, uçaklar, sohbet ve rotor

## Aircraft scatter

**Aksesuarlar › Aircraft scatter**: 144 MHz ve üstünde, DX lokatörüyle NBMODES uçak konumlarını okur (adsb.fi, yedek olarak OpenSky) ve bir uçak ortak hacmi geçtiğinde uyarır. Pencere uçağı, irtifayı (FL ve metre), pencerenin başlangıcını ve süresini ve Doppler'i gösterir. Seçenekler ufkunuzun altındaki ve geliş açısı çok yüksek olan uçakları dışlar; pencereleri KST ile DX'e gönderebilirsiniz. **☰ › Araçlar › Aircraft data (exchange with the services)…** (uçak verileri: hizmetlerle alışveriş) penceresi adsb.fi, VHF e Superiori ve OpenSky ile yapılan tüm alışverişi gösterir.

## KST sohbeti

**Aksesuarlar › Chat & Cluster › KST sohbeti…**: üç bölmeli ON4KST istemcisi (mesajlar, istasyonlar, yazma); her istasyonun mesafesi ve azimutu, bir uçak noktası (mor = şimdi, kırmızı = 3 dakika içinde) ve istasyon PSK Reporter'da doğrulanmışsa yeşil bir kare ile. Parola yalnızca Windows anahtar zincirinde kalır. 160/80 m'de Low Band odasını kullanır.

## DX cluster

**Aksesuarlar › Chat & Cluster › DX cluster…**: bant ve mod filtreli pencere; tıklama = QSY ve DX çağrısı, çift tıklama = çağır. Bir çözüme sağ tıklayarak cluster'a veya DXSummit'e spot gönderebilirsiniz (her zaman onayla). **Telnet cluster** penceresi sunucunun metnini gösterir.

**DM4X cluster** (dm4x.ddns.net:8500, PSK Reporter spotları): PSK Reporter alt çizgisi açıkken çağrı işaretiniz ve «-7» ile kendiliğinden bağlanır. Sizi spotlayan istasyon hemen, 30 dakika boyunca sarı alt çizgiyle gösterilir; spotlayanın bildirdiği 6 karakterli lokatör CALL3.TXT'yi düzeltir. Bağlantı için 60 s'ye kadar beklenir, yeni denemeler 60 s'den itibaren.

## Beni kim duyuyor ve tropo/Es uyarısı

- **Aksesuarlar › Pencereler › Beni kim duyuyor (PSK Reporter)…**: son yarım saatin ülkesi, istasyonları, mesafesi, SNR'si ve azimutu.
- **Tropo/Es uyarısı**: çözümleriniz 2 m'de 800 km'nin veya 6 m'de 1500 km'nin ötesinde mesafeler gösterirse NBMODES yön ve istasyonlarla uyarır. Yalnızca sizin çözümlerinizi kullanır, ağ kullanmaz.

## Rotor

**Araçlar › Rotor (rotctld)…**: Hamlib'in rotctld sunucusuyla bir çözüme çift tıklama anteni DX'e çevirir; DX lobun dışındayken bir uyarı söyler. Aircraft scatter için UDP üzerinden PstRotator da vardır (port 12040).

**☰ › Araçlar › Station (rotator, power, SWR)…** (istasyon: rotor, güç, SWR) rotoru (Turn, Stop, To DX, Long path düğmeleri) ve telsizin güç ölçerini tek pencerede toplar. Meteor scatter modlarında rotor A/B sıcak noktalarına yönelebilir.

# Uydular ve crossband

**Araçlar › Crossband RX/TX (uydular, split)...** farklı bantlarda almak ve göndermek içindir:

- **QO-100** (FT8/FT4, ters çevirmeyen);
- **RS-44** (ters çeviren: uplink LSB'de gider);
- **160 m Asya** (split 1840/1908 kHz);
- **özel bir çift**.

Nasıl çalışır:

1. **«Telsiz» veya «Taklit» Split Çalışma** gerekir: RX ve TX telsize ayrı gider.
2. Transverter, upconverter veya LNB osilatörleri **Ayarlar › Frekanslar** içine girer: downlink bandında RX kaydırması, uplink bandında TX kaydırması.
3. Çift yalnızca RX frekansı onun frekansına yakınken etkindir. Frekansın altında «⇄ TX … MHz» görünür (TX reddedilecekse turuncu).
4. **Yayın asla otomatik değildir** ve telsiz hesaplanan TX frekansında değilse veya uplink transponder dışındaysa reddedilir.
5. QSO LoTW'nin istediği gibi loglanır: FREQ/BAND'de uplink, FREQ_RX/BAND_RX'te downlink, PROP_MODE SAT ve SAT_NAME.

**RX düzeltmesi** QO-100 LNB'sinin kaymasını telafi eder: beacon olması gereken yere düşene kadar ayarlayın.

# SDR ve geniş bant dinleme

## SDR kaynakları

**Dosya › SDR alış kaynağı…** telsiz sesinin yerine (veya yanına) bir SDR bağlar:

- ayrı kurulmuş SDRplay API'si ile **SDRplay** (RSP1 ve ailesi);
- **TCI I/Q** (ExpertSDR, SunSDR);
- Icom DLL'i ile IC-7610 I/Q çıkışı dahil HDSDR için **ExtIO**; DLL, NBMODES ile aynı mimaride olmalıdır (x64 sürümüyle 64 bit DLL, x86 sürümüyle 32 bit DLL);
- **Ağ üzerinden RTL-SDR (rtl_tcp)**: adres ve seçenekler «Dosya veya DLL» alanında, örneğin `192.168.1.20:1234 gain=30 ppm=-2`; boş = 127.0.0.1:1234;
- ağ üzerinden **KiwiSDR** (I/Q veya ses), yalnızca alış;
- ağ üzerinden **SpyServer** (Airspy, HF+, RTL-SDR), yalnızca alış;
- REST API ile **SDRangel**.

NBMODES'un doğrudan kontrol etmediği SDR'ler SDRangel ile kontrol edilir.

### Çift dinleme

Aynı I/Q akışından NBMODES **iki frekansı birlikte** dinleyebilir (örneğin 144,360'ta MSK144 ve 144,370'te FSK441), iki kod çözücü ve iki MS ekranıyla. Yayın hâlâ tektir, telsizden.

## HF geniş bant dinleme

**Araçlar › HF geniş bant dinleme (SDR)…** DXpedition'ların nerede çalıştığını bulmak için birçok kanalı birlikte çözer:

- frekansları virgülle ayırarak yazın, mod ile de (`14.074, 14.080 FT4, 14.090 FT8+FT4`), veya tüm dijital segment boyunca her 2,8 kHz'de bir kanal için **Doldur**'u kullanın;
- modlar FT8, FT4, FT2 veya karışık (FT8+FT4, FT8+FT4+FT2) olabilir;
- **Duyulan DX** sekmesi yeni DXCC'leri vurgular; cluster'a veya DXSummit'e spotlar her zaman onay ister; PSK Reporter isteğe bağlıdır ve kapalıdır;
- **DX alerts** (DX uyarıları) sekmesinde çağrılacak her DX için, duyulduğu bantlar ve modlarla bir satır vardır;
- küçük bir sinir ağı her kanalın spektrumuna bakar ve sinyal olanlara öncelik verir.

**Kaç kanal?** Eski bir PC'de (2 çekirdek, 4 GB): en fazla yaklaşık **8 FT8 veya FT4 kanalı ya da 4 FT2 ya da 4 FT8+FT4**. Yeni bir PC'de: 20'ye kadar FT8 veya FT4 kanalı. PC yetişemezse durum satırı «N periyot atlandı» der.

# Log ve ağ hizmetleri

- **ADIF logu**: WSJT-X'teki gibi. «Daha önce çalışılan» doğrudan ADIF logundan okunur.
- **QRZ Logbook ve Club Log**: *Dosya › Log › Log yükleme (QRZ, Club Log)*. QSO bitince yüklenir; kimlik bilgileri anahtar zincirinde kalır; bir yükleme başarısız olursa kuyrukta kalır.
- **JTDX'ten seçenekler** (varsayılan olarak kapalı): QSO yorumunda mesafe, çağrı işaretini kopyalayan çift tıklama, çıkışta boş DX Call ve Grid.
- **FT8 bant programı**: her saat için bantlı 24 saatlik bir UTC tablosu; değişiklik asla TX veya QSO sırasında olmaz.
- **CALL3.TXT ve LoTW**: *Dosya › Listeler ve veritabanları* CALL3.TXT'yi ve LoTW listesini günlük olarak da günceller ve eksik lokatörleri G7VRD'den doldurur. Programla birlikte kurulan CALL3.TXT, IC8TEM'in loglarından sabit lokatörleri (`// [NBMODES-FISSI]` bloğu), vhf.csv'yi ve JTDX call3'ü zaten içerir; yeni bir sürümün ilk başlatılışında CALL3.TXT dosyanız bir kez yeniden yazılır (öncekisi CALL3.bak içinde kalır). Elle girdiğiniz kayıtlar her şeyin üstünde kalır. 1.11.0'dan itibaren CALL3.TXT saniyenin bir kesrinde okunur; öğrenilen lokatörler en fazla saatte bir ve kapanışta yazılır, liste yeniden okunurken durum çubuğu «Preparing the callsign list…» («çağrı işareti listesi hazırlanıyor…») gösterir.
- **Değişen lokatörler**: bir istasyon en az 3 periyot boyunca 2 farklı dakikada CALL3'ten farklı bir lokatör gönderirse NBMODES onu günceller. Küçük bir ağ gerçek sonuçlardan öğrenir ve yalnızca daha katı olabilir.

# Kontrol araçları

## Ayrıntılı log

Her test sürümü ayrıntılı logu `NBMODES-verbose.log` veri klasörüne (`%LOCALAPPDATA%\NBMODES-IC8TEM`) **UTC** zamanıyla yazar. PC özelliklerini, her çözümü, her oto sıra, Multi Answer, Av ve geç aşama seçimini, değiştirilen her seçeneği (önce → sonra) ve kaynak ölçümlerini içerir. Bir şey ters gittiğinde gönderilecek ilk şeydir.

Eski satırlar her gün için bir dosya olarak `verbose-archive` klasörüne gider; 1.11.0'dan itibaren **Arşivde tut** süresinden (varsayılan 30 gün) eski dosyalar kendiliğinden silinir. Geçerli dosya asla silinmez.

## Sorun bildir

**Yardım › Sorun bildir…** IC8TEM'e göndermek için ayrıntılı log, ALL.TXT ve ekran görüntüleriyle bir zip hazırlar.

## NBMODES yanıt vermediğinde

1.11.0'dan itibaren NBMODES kendi penceresini izler. Pencere **60 saniye** donmuş kalırsa (başlatmadan hemen sonra, bir iletişim penceresi açıkken veya uzun işlemler sırasında daha uzun), destek paketini kendisi hazırlar ve **Masaüstü**'ne (veya Belgeler'e) kaydeder, ardından paketi nereye koyduğunu gösteren **«NBMODES is not responding»** («NBMODES yanıt vermiyor») penceresini açar; paketi ne yaptığınızı birkaç sözcükle anlatarak IC8TEM'e gönderin. **Wait** (bekle; NBMODES toparlanırsa pencere kendiliğinden kaybolur) veya **Kapat** (NBMODES hemen kapanır) seçin. NBMODES asla kendiliğinden kapanmaz.

## Kaynaklar

**Yardım › Kaynaklar (RAM ve CPU)…** her sürecin RAM ve CPU'sunu PC'nin yüzdesi olarak gösterir. %30'un üzerinde (60 s ortalama) bir uyarı başlar. Aynı ölçümler her 5 dakikada bir logdadır (`RISORSE` satırları).

## Otomatik güncellemeler

**Yardım › Otomatik güncellemeler…** (yalnızca Windows): NBMODES GitHub'ı **her başlatmadan** yaklaşık 90 saniye sonra ve ardından **her 24 saatte bir** kontrol eder; GitHub yanıt vermezse bir saat sonra yeniden dener. **Şimdi denetle** her zaman kullanılabilir. Yalnızca resmî sürümlere bakar. Yeni sürümü kendisi indirir, kontrol eder (SHA-256) ve **«Şimdi kurulsun mu?»** diye sorar. **Şimdi kur** seçilince, istasyon boştaysa NBMODES **hemen** kapanır ve aynı telsizle yeniden başlar. Yayındaysanız, TX Etkinleştir açıksa veya başka bir pencere açıksa, bir uyarı ne yapılacağını söyler; hiçbir şey yapmazsanız güncelleme, istasyon, fare ve klavye 2 dakika hareketsiz kalınca kendiliğinden başlar. **Sonra** ile bir sonraki başlatmada yeniden sorar. Kurmadan önce bir yedek kopya alır ve bir şey ters giderse önceki sürüme döner. Yedek kopya (`.nbm-old` klasörü) yeni sürümün ilk başarılı başlatılışında silinir; yeni sürüm başlamazsa önceki sürümü sürümler sayfasından yeniden kurun. Bir yayını asla kesmez. GitHub token'ı gerekmez. 1.9.0 veya 1.10.0 kullanıyorsanız en son sürümü bir kez elle kurun («1.11.0'a nasıl geçilir» bölümüne bakın). Seçeneğin adı **Check, download and verify by itself, then ask before installing**'dir (kendiliğinden kontrol et, indir ve doğrula, sonra kurmadan önce sor; varsayılan olarak açık).

## Kaydedilen dosyalar

«Kaydedilen dosyaları 30 gün sonra kaldır» ve «Kaydedilen WAV dosyalarını sakla» yalnızca programın verdiği adları taşıyan dosyaları siler, klasördeki başka dosyaları asla silmez. 1.19.0'dan beri kaydedilen WAV dosyaları en fazla 5 GB yer kaplar (başka bir boyut da seçebilirsiniz).

## FT8 kod çözücü karşılaştırması

**Görünüm › FT8 kod çözücü karşılaştırması…** her FT8 periyodu için her çözümün nereden geldiğini gösterir:

| Sütun | Anlamı |
|---|---|
| UTC tarih ve saat, bant, MHz, mod | periyot |
| Kod çözücü | *beta8* (tek iş parçacıklı) veya *çok iş parçacıklı* |
| Toplam | periyodun tüm satırları |
| b8 geçiş 1, 2, 3 ve b8 toplam | WSJT-X 3.3.0-beta8 FT8 kod çözücüsünün üç geçişi |
| SD | çok iş parçacıklı kod çözücünün SD kod çözücüsü |
| BP+OSD | çok iş parçacıklı kod çözücünün normal LDPC'si |
| FT8S | çok iş parçacıklı kod çözücünün FT8S kod çözücüsü |
| Diğer | kayma kurtarma, NB2, a7, a8 |

beta8 geçişleri yalnızca tek iş parçacıklı kod çözücüde vardır; SD, BP+OSD ve FT8S yalnızca çok iş parçacıklıda. Toplamlar pencerenin altındadır. Aynı veriler **NBMODES-decoder-benchmark.csv** dosyasına (ALL.TXT'nin yanında, Excel veya LibreOffice ile açılır) ve ayrıntılı loga (`BENCHMARK DECODER` satırları) gider. Geç aşama çözümleri burada sayılmaz: kendi `FASE TARDIVA` satırları vardır.

## Paralel JTDX

**Araçlar › Testler ve karşılaştırmalar › Paralel JTDX (karşılaştırma)**: JTDX'i aynı ses üzerinde CAT ve PTT olmadan açar ve çözümleri periyot periyot karşılaştırır. Kapatınca her şey eskisi gibi olur.

# Sık karşılaşılan sorunlar

| Belirti | Ne kontrol edilmeli |
|---|---|
| Çözüm yok | Durum kartı: ses var mı? Kırmızı saat? (NTP sapması 0,5 s'nin üzerinde) |
| Geç çözümler, kaybolan periyotlar | *Kod Çöz › PC gücü*: aday seyreltmeyi Otomatik'te bırakın; diğer programları kapatın; `NBM decode load level` satırlarına bakın |
| «CAT: missing replies» | Başka bir program aynı CAT portunu kullanıyor: onu NBMODES rigctld sunucusuna bağlayın |
| TX başlamıyor | Watchdog doldu mu? Periyotta çok mu geç (FT8'de 4,5 s'nin ötesinde)? Split olmadan crossband etkin mi? |
| Bant telsiz tarafından reddedildi | Telsizde o bant yok: başka bir frekans veya transverter seçin |
| AP satırları geç görünüyor | A priori filtresidir: onayı bekleyin veya karşılaştırmada eşiği düşürün |
| Pencere ekrana sığmıyor | *Görünüm › Ana pencere düzeni › Otomatik* ve 1600×900'ün altında *Küçük ekran*; ya da kompakt veya JTDX görünümü |
| Güncellemeler gelmiyor (1.9.0 veya 1.10.0) | En son sürümü GitHub'daki x64 veya x86 kurulum programıyla bir kez elle kurun |
| İkinci bir NBMODES yayın yapamıyor («yalnızca dinleme») | Başka bir NBMODES aynı telsizi kontrol ediyor: onu kapatın ve bunu yeniden başlatın |
| Telsiz yanıt vermiyor, 45 s sonra kırmızı kutu | Telsizin USB kablosunu birkaç saniye çıkarın (veya telsizi kapatıp açın): NBMODES kendiliğinden yeniden bağlanır |
| Program kapanıyor veya donuyor | 60 s donarsa «NBMODES is not responding» («NBMODES yanıt vermiyor») penceresi Masaüstü'nde bir zip hazırlar: onu IC8TEM'e gönderin. Aksi hâlde *Yardım › Sorun bildir…* ve zip'i gönderin |

# Yararlı kısayollar

| Tuş | İşlem |
|---|---|
| F1 | Çevrimiçi WSJT-X kullanım kılavuzu |
| F2 | Ayarlar |
| F3 | Klavye kısayolları |
| Ctrl+Shift+M | ☰ menüsü (her görünümde) |
| Esc | TX'i durdur |
| Alt+F1…F6 | TX'i etkinleştir ve Tx1…Tx6 gönder |
| Ctrl+Shift+P | Kompakt görünüm |

Tam liste **Yardım › Klavye kısayolları** ve **Yardım › Özel fare komutları** içindedir.

# Teşekkürler

NBMODES-IC8TEM, **IC8TEM** tarafından yazılmış özgür bir yazılımdır (GPL-3.0) ve şunlara dayanır:

- K1JT, K9AN, G4WJS ve WSJT ekibinin **WSJT-X**'i;
- **JTDX** (renkler, filtreler, oto sıra, çeviriler);
- LZ2HV'nin **MSHV**'si (Multi Answer, meteor scatter modları, FT8/FT4 kod çözücüleri);
- **WSJT-Z** ve çatalları (Av WP+);
- **VU2CPL** (ortak taban için fikirler);
- IZ6NNH'nin **MadModem**'i (kayma kurtarma).

**Beta test kullanıcılarına** özel teşekkürler:

- **Pierluigi, IK0NHT (ex IU0DHV)**
- **Giuseppe, IK7FPV**
- **Johan, IW2DNI**
- **Fabio, IZ7NLJ**
- Davide, IU2SLB · Erwin, DK5EW · Davide, IW1DQS · Tamara, IU1TKT · Ivan, IZ0JNY · Cristian, IU6PPX · Giuseppe, IT9FTP · Luigi, IZ8DSX · Simona, IU5HIU · Giacobbe, IC8FAX · Claudio, IU8RYQ · Mario, IU1DOF · Mauro, IK0CHU · Emiliano, IK3BNO · Luca, IK5AEQ · Simone, IZ0BTV · Angelo, IK3JLT · Francesco, IZ7AUH · Carmelo, IT9RWB · Maurizio, IU1MJS · Claudio, IV3DXW · Paolo, IW1ACL · Fabrizio, IZ1DNQ · Gaetano, IK0LYL · Gianni, IU8MHG · Stefano, IK2JUG · Salvo, IT9SVJ · Oreste, IZ8EDJ · Luca, IZ5MMT · I2SVA · Rick, DV6YDG · Carlo, IZ1KGY · Massimo, I5MZY · Felipe, CE3SX · Paolino, IK6BFH · IK4ICZ · Steffen, DD0VF · Davide, IZ8ESX; Francesco, IK0XBX · Andrea, IW0QOX · Mario, IC8AIK

ve test sürümlerini deneyen ve loglarını gönderen tüm radyo amatörlerine.
