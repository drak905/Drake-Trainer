// Drake Trainer Web App (Vietnamese is the default language, English is one click away)
(function() {
  let allTrainers = [];
  let currentFilter = 'all';
  let currentQuery = '';
  let currentTrainer = null;

  // ---------------------------------------------------------------------------
  // Language handling
  // Default: Vietnamese. ?lang=en|vi in the URL wins and is remembered; otherwise
  // the choice saved in localStorage is used.
  // ---------------------------------------------------------------------------
  const LANG_KEY = 'drake-trainer-lang';
  const LANGS = ['vi', 'en'];
  let lang = detectLang();

  function detectLang() {
    let fromUrl = null;
    try { fromUrl = new URLSearchParams(window.location.search).get('lang'); } catch (e) {}
    if (fromUrl && LANGS.indexOf(fromUrl.toLowerCase()) !== -1) {
      fromUrl = fromUrl.toLowerCase();
      saveLang(fromUrl);
      return fromUrl;
    }
    try {
      const saved = window.localStorage.getItem(LANG_KEY);
      if (saved && LANGS.indexOf(saved) !== -1) return saved;
    } catch (e) {}
    return 'vi';
  }

  function saveLang(l) {
    try { window.localStorage.setItem(LANG_KEY, l); } catch (e) {}
  }

  // Vietnamese UI text. Static page text keeps its English original in the HTML
  // (data-i18n / data-i18n-html / data-i18n-ph / data-i18n-title); a key missing
  // here falls back to that English text. Keys used by JavaScript also have an
  // English entry in STR.en.
  const STR = {
    vi: {
      page_title: 'Drake Trainer — Trainer game hiệu năng cao & overlay trong game',
      meta_desc: 'Bộ sưu tập lưu giữ trainer game tùy chỉnh, DLL proxy gốc, plugin BepInEx Harmony, overlay ImGui và bản vá di động cho 51 game của Drake.',
      nav_trainers: 'Trainer',
      nav_translations: 'Bản Việt hóa',
      nav_arch: 'Kiến trúc',
      nav_downloads: 'Tải xuống',
      hero_pill: '100% độc lập • Không cần công cụ ngoài • Hai cách cài chỉ với một cú nhấp',
      hero_title: 'Trainer game hiệu năng cao<br><span class="gradient-text">Chế tác đến từng chi tiết</span>',
      hero_sub: 'Lưu giữ <span id="hero-count">51</span> trainer tùy chỉnh trong game, DLL proxy gốc, plugin BepInEx Harmony và bản vá bytecode. Mọi bản phát hành đều di động, không phá hủy dữ liệu và kèm mã nguồn đầy đủ để tự biên dịch lại.',
      search_ph: 'Tìm theo tên game, engine, tính năng (ví dụ: Bất tử, ImGui, Unity, Nhảy)...',
      clear_search: 'Xóa tìm kiếm',
      chip_all: 'Tất cả',
      chip_vi: 'Có bản Việt hóa',
      catalog_title: 'Danh mục trainer',
      catalog_desc: 'Hiển thị <span id="filtered-count">16</span> trên <span id="total-count">16</span> game được hỗ trợ',
      web_search_title: 'Tìm trên web một game hoặc trainer bất kỳ',
      web_search_btn: 'Tìm game trên web',
      request_btn: '+ Yêu cầu trainer mới',
      nomatch_title: 'Không tìm thấy trainer nào cho',
      nomatch_desc: 'Game này chưa có trong danh mục hiện tại, nhưng bạn có thể tìm trên web hoặc yêu cầu trainer riêng bên dưới:',
      nomatch_google: '🌐 Tìm trên Google',
      nomatch_steam: '🎮 Tìm trên Steam Store',
      nomatch_pcgw: '📖 Tìm trên PCGamingWiki',
      nomatch_req: '💡 Yêu cầu trainer này trên GitHub',
      trans_title: 'Các bản Việt hóa được lưu giữ',
      trans_desc: '<span id="trans-count-desc">36</span> bản vá Việt hóa hoàn chỉnh được xây dựng song song với bộ công cụ dịch ngược',
      badge_custom_cpp: 'C++ tùy chỉnh',
      dl_vi: 'Tải bản Việt hóa (.zip) →',
      tr_afterimage: 'Mod Lua UE4SS dịch chữ của game trực tiếp trong bộ nhớ (khoảng 10.400 mục) và vẽ bằng một font serif mảnh có dấu tiếng Việt. Không sửa file game nào. Hãy để Options > Game > Language là English: gói dịch từ tiếng Anh và không thêm mục nào vào menu ngôn ngữ. Đã xem trong game: menu chính, chọn hồ sơ, tùy chọn, menu tạm dừng (vật phẩm, trang bị, thiên phú, nhiệm vụ, thành tựu). Chưa xem: hộp thoại cốt truyện. Nhật ký nhiệm vụ mới dịch một phần. Bản Steam.',
      tr_astral: 'Thay file chữ tiếng Anh của game bằng bản dịch tiếng Việt cho toàn bộ 13.808 mục: hội thoại, phép thuật, đặc quyền, menu và hướng dẫn (file gốc được giữ thành .VANILLA). Danh sách ngôn ngữ nằm trong file exe nên ô English giờ hiện tiếng Việt: trong Options > Gameplay > Text Language hãy chọn English. Giọng nói, chữ trong hình ảnh và tên riêng vẫn là tiếng Anh. Làm cho game 2.7.6 (Epic). Chưa thử trong một phiên game thật (Epic chưa biết thư mục cài mới). Gỡ hoàn toàn được; Epic "Verify" sẽ trả lại tiếng Anh, khi đó hãy chạy lại Install.bat.',
      tr_bo: 'Plugin BepInEx 5 thêm tiếng Việt vào menu ngôn ngữ của chính game: khoảng 3.100 chuỗi giao diện, vật phẩm, nhiệm vụ và truyện cùng đủ 1.857 câu thoại, vẽ bằng font Noto Sans (OFL) dựng lúc chạy. Chọn Options > Gameplay > Language > Tiếng Việt. Không sửa file game nào; dùng chung BepInEx với trainer. Làm và thử trên bản GOG 59597633621004325: tự kiểm thử 17/17 đạt và đã xem các màn hình chính trong game. Chưa kiểm từng dòng: mọi câu thoại và chữ của trùm / DLC.',
      tr_cristales: 'Plugin BepInEx 5 + HarmonyX dịch đầy đủ 13.000 chuỗi Articy (9.951 câu tiếng Anh gốc) cùng toàn bộ 5 phụ đề phim SRT sang Tiếng Việt, tự dựng 4 font Noto Sans SDF 229 ký tự lúc chạy, bật mặc định khi vào game và nhấn F10 để chuyển nhanh Tiếng Việt ↔ English. Không sửa file game gốc và chạy song song cùng Trainer.',
      tr_deadcells: 'Thêm Tiếng Việt làm ngôn ngữ mới (tiếng Anh và các ngôn ngữ khác vẫn còn): 5.594 đoạn chữ (menu, vật phẩm, đột biến, kẻ địch, khu vực, hội thoại, truyện, DLC) và chữ cái tiếng Việt được thêm vào mọi font Latin. Ở màn hình tiêu đề chọn Options > Language > Tiếng Việt (game chỉ cho đổi ở màn hình tiêu đề). Trình cài vá deadcells.exe, thêm res1.pak và sao lưu bản lưu. Làm trên bản Epic 1.25.2Win-8b5231cd25. Đã thử cài / gỡ trên bản sao tệp game; chưa kiểm bằng cách chơi trọn một ván: chữ có vừa khung ở mọi bảng hay không.',
      tr_dg: 'Thêm Tiếng Việt vào danh sách ngôn ngữ của chính game (Options > Language, mục cuối): dịch đủ 5.302 đoạn chữ, kèm font Noto Serif. Giọng nói (hơn 3.800 tệp âm thanh), chữ vẽ trong hình ảnh và số sát thương vẫn là tiếng Anh. Trình cài kiểm tra mã băm data.win và chọn đúng bước: chỉ Việt hóa, hoặc Việt hóa cùng trainer (Install.bat -WithTrainer). Bản Epic. Trình cài được kiểm chứng bằng mã băm tệp; không có ghi chép chạy thật. Sau khi cập nhật hoặc Epic "Verify", hãy chạy lại Install.bat.',
      tr_ghostsong: 'Proxy winmm.dll thêm tiếng Việt vào bộ chọn ngôn ngữ của game (569 chuỗi giao diện và 5.261 mục thoại / chữ; font có sẵn của game đã đủ mọi chữ cái tiếng Việt). Trong Settings > Game chọn dòng Language và bấm mũi tên phải cho tới khi hiện Tiếng Việt (sau Korean). Nó dùng lại ô ngôn ngữ thứ 9 chưa dùng của game (tiếng Bồ Đào Nha). Không sửa file game nào. Làm cho bản 1.2.12b và đã thử trên bản GOG. Dùng chung được với trainer.',
      tr_guac: 'Thêm Tiếng Việt làm ngôn ngữ thứ 7 (menu, hội thoại, hướng dẫn, thành tựu, màn hình tải, Move List). Chọn Options > Language. Gói chỉ chứa các tệp chênh lệch xdelta: chúng biến Game.exe và misc.dat của chính bạn thành tệp đã vá và chỉ khớp với bản Epic GuacSTCE_29-06-2023_16-43-23+66; trình cài dừng trước khi đổi gì nếu là bản khác. Đã xem trực tiếp: danh sách ngôn ngữ, màn hình chính, tạm dừng, tùy chọn, lưu và danh sách chiêu, cùng HUD. Dùng chung được với trainer. Chưa thử trên Windows tiếng Việt.',
      tr_knightica: 'Plugin BepInEx thêm Tiếng Việt vào danh sách ngôn ngữ của chính game: đủ 1.816 chuỗi (giao diện, Chỉ Huy, Binh Chủng, Vật Phẩm, Phép Thuật, Thế Giới và Bách Khoa) kèm bộ font Noto Sans SDF (134 ký tự có dấu). Trong Settings > Language hãy chọn Tiếng Việt. Không sửa file game nào. Tự kiểm thử đạt (8/8 hook, 6/6 bảng được nạp, 0 ký tự thiếu) và ảnh chụp xác nhận chữ hiển thị đúng. Bản Epic; dùng chung được với trainer.',
      tr_motd: 'Thay bảng chữ tiếng Anh của game bằng bản dịch Việt: đủ 3.221 chuỗi (menu, hội thoại, nhật ký, nhiệm vụ, vật phẩm), cùng font Cardo được thêm 64 chữ cái tiếng Việt. Không cần UE4SS, không sửa file game nào. Hãy để Options > Gameplay > Language là English: gói thay chữ tiếng Anh bằng tiếng Việt. Ô chọn ngôn ngữ vẫn hiện English. Đã thử với game 2.3.6, chạy thẳng từ exe shipping; chưa thử khi mở từ Epic launcher và chữ hội thoại NPC. Sau khi game cập nhật hãy chạy lại Install.bat.',
      tr_9years: 'Plugin BepInEx thêm tiếng Việt vào bộ chọn ngôn ngữ của chính game: 839 chuỗi giao diện và đủ 1.488 câu thoại (27 đoạn hội thoại). Chọn OPTIONS > GAME > LANGUAGE > Tiếng Việt (mục cuối), rồi di chuyển xuống dòng khác để xác nhận. Khi chọn tiếng Việt, font của game được đổi sang Noto Sans (OFL). Không sửa file game nào; dùng chung BepInEx với trainer. Làm và thử trên GOG v1.0.41: tự kiểm thử 17/17 đạt, đã xem các màn hình chính và một hộp thoại trong game. Chưa kiểm từng cái: mọi câu thoại và thẻ.',
      tr_roguelegacy: 'Plugin AppDomainManager + HarmonyX thêm Tiếng Việt vào Options > Language (bật sẵn sau khi cài): đủ 1.619 chuỗi LocStrings, vẽ bằng 4 font FNA Noto Sans dựng lúc chạy (134 ký tự có dấu, 0 ký tự thiếu). Không sửa file game nào. Bản Epic v1.4.1e (32-bit). Dùng chung được với trainer: cả hai dùng chung RLModLoader.',
      tr_voidwrought: 'Plugin BepInEx thêm tiếng Việt làm ngôn ngữ thứ 12: đủ 1.802 đoạn chữ (menu, HUD, hội thoại, truyện, nhật ký, di vật, credits), kèm font Noto Sans cho các nguyên âm chồng dấu. Trong Settings > Game > Language bấm mũi tên phải cho tới Tiếng Việt (mục cuối, sau Hungarian). Không sửa file game nào. Bản Epic Win.1.1.33: tự kiểm thử 13/13 đạt và đã chụp ảnh; chưa kiểm: từng câu thoại, và các nhãn rất chật có thể bị chen. Khi gỡ, ngôn ngữ đã lưu được đặt lại thành English.',
      tr_wol: 'Plugin BepInEx thêm Tiếng Việt ngay sau English trong Options > Language (bấm mũi tên phải một lần từ English): 1.948 đoạn chữ riêng biệt (225 chữ menu / HUD, 204 phép thuật, 314 di vật, 18 trang phục, 192 hội thoại, 109 tên người nói). Không sửa file game nào, và menu gỡ lỗi Backspace vẫn dùng được (vẫn là tiếng Anh). Bản Epic; đã thử với cả Assembly-CSharp.dll có menu gỡ lỗi và bản gốc. Bản lưu không bao giờ ghi tiếng Việt: lựa chọn của bạn nằm trong một tệp cấu hình BepInEx.',
      tr_wbdt: 'Gói Việt hóa thay tệp ngôn ngữ Thụy Điển của game bằng bản dịch Việt: 514 chuỗi (menu, hội thoại, vật phẩm, mật khẩu), kèm hai font Dragon Viet Sans có đủ dấu tiếng Việt. Chọn tiếng việt trong Tùy chọn → Ngôn ngữ. Không sửa wb.exe.',
      tr_neon: 'Gói Việt hóa thêm mục TIẾNG VIỆT vào menu ngôn ngữ của game: 2.631 mục dịch (menu, hội thoại, vật phẩm, mô tả), dùng một font Việt tạo lúc game chạy từ LiberationSans có sẵn trong game. Chọn TIẾNG VIỆT trong Options → Language. Không sửa file game; dùng chung lõi BepInEx với trainer nên cài riêng hoặc cài cả hai đều được. Hãy mở game bằng Epic Games Launcher.',
      tr_etg: 'Gói Việt hóa thêm mục TIẾNG VIỆT vào Options → Gameplay → Language: 5.920 đoạn dịch (menu, vật phẩm, kẻ địch, synergy, hội thoại), dùng một font Noto Sans dựng sẵn thành ảnh bitmap. Không cần mở app Epic để chạy game. Không sửa file game; dùng chung lõi BepInEx với trainer nên cài riêng hoặc cài cả hai đều được.',
      tr_20xx: 'Gói Việt hóa thay ngôn ngữ Ý của game bằng tiếng Việt: 1.894 ô dịch trong 10 file dữ liệu, cùng 47 bảng font được thêm 100 ký tự có dấu. Chọn Tiếng Việt trong Settings > Language (sau Português). Có sao lưu và Uninstall.bat khôi phục theo mã băm; Epic Verify cũng trả lại tiếng Ý. Chưa xem trong game: chữ nhặt đồ, cửa hàng, giới thiệu boss. Dùng chung được với trainer.',
      tr_nuh: 'Gói Việt hóa thêm TIẾNG VIỆT làm ngôn ngữ thứ 12 của game: 1.436 mục chữ được dịch, một họ font Exo 2 (giấy phép OFL) cho cả hai hệ chữ của game. Vào Options > LANGUAGE ở màn hình tiêu đề và chọn TIẾNG VIỆT. Không sửa file game nào; trình cài kiểm tra mã băm bản 1.0.5; Uninstall.bat đưa ngôn ngữ đã lưu về English. Dùng chung lõi BepInEx với trainer. Đã xem: tiêu đề, Options, hội thoại hướng dẫn, HUD, menu tạm dừng. Chưa xem: thẻ lên cấp, màn kết thúc, cửa hàng. Bản dịch có hỗ trợ máy, chưa có người Việt bản ngữ đọc lại.',
      tr_crashlands: 'Gói Việt hóa đặt tiếng Việt vào chỗ của tiếng Trung (zh-CN) trong game: khoảng 8.830 đoạn chữ (86.000 từ: menu, vật phẩm, sinh vật, nhiệm vụ và toàn bộ hội thoại cốt truyện) trong 5 tệp json. Không sửa Crashlands.exe và data.win; khi đã cài, tiếng Trung sẽ không còn. Trong game vào Settings > Interface > Language rồi bấm mũi tên phải một lần để tới Tiếng Việt. Đã xem trực tiếp (trên bản sao): menu chính, cài đặt, màn chọn chế độ và độ khó, phụ đề mở đầu, khoảng 40 câu hội thoại đầu game, menu tạm dừng, bảng nhân vật, nhiệm vụ và bản đồ. Chưa xem: mô tả vật phẩm và sinh vật, chế tạo, cửa hàng, boss, nhiệm vụ về sau, chế độ sandbox và creative. Bản dịch có hỗ trợ máy, chưa có người Việt bản ngữ đọc lại. Dùng chung được với trainer.',
      tr_guac2: 'Gói thêm Tiếng Việt làm mục thứ 10 của Options > Language, nên không ngôn ngữ nào bị mất (gói dùng ô ChineseTraditional còn trống của game). Khoảng 3.190 đoạn chữ riêng biệt (menu, hội thoại, nhiệm vụ phụ, nâng cấp, cúp, hướng dẫn, credits) được dịch và các chữ cái tiếng Việt được thêm vào font của game. Chỉ Game64.exe và misc.dat bị đổi: trình cài kiểm tra SHA-256 của chúng, giữ bản gốc trong VietnamesePatch_backup, và Uninstall.bat (hoặc Verify của Epic) trả chúng lại. Trong game vào Options > Language > Tiếng Việt rồi xác nhận bằng Yes. Hãy mở game từ Epic Games launcher (không có đăng nhập Epic thì game thoát); nếu lần mở đầu chỉ hiện cửa sổ đen, hãy thêm tham số khởi động -window. CHƯA XEM TRONG GAME: chưa thấy màn hình nào với gói này vì game chưa từng được mở. Danh sách ngôn ngữ, menu, hội thoại, HUD, cửa hàng, bản đồ, credits, độ vừa của chữ trong khung và hình dạng chữ mới ở font nhỏ đều chưa kiểm, và chữ tiếng Anh vẽ sẵn trong ảnh của resources.dat sẽ vẫn là tiếng Anh. Đã kiểm ngoài game bằng hash: các tệp dựng lại, cài, cài lại và gỡ trên thư mục thử, và 23 tệp ngôn ngữ giữ nguyên số dòng. Bản dịch có hỗ trợ máy, chưa có người Việt bản ngữ đọc lại. Dùng chung được với trainer.',
      tr_bermuda: 'Gói đặt Tiếng Việt vào chỗ của ngôn ngữ Français (Canada) trong game (có cả bản Windows lẫn macOS Universal). Trong game vào Options (biểu tượng bánh răng ở menu chính) > Language rồi chọn Tiếng Việt (dòng sau français (France)). Cả 400 đoạn chữ trong cơ sở dữ liệu chữ của game được dịch (menu, tùy chọn, điều khiển, credits, thành tựu, tên đảo, hội thoại cốt truyện, thông báo lỗi); tên như Milton, Quack và Kraken giữ tiếng Anh. Khi bật tiếng Việt, font NotoSansCJK có sẵn của game thay cho Futura. Không sửa file game nào: proxy winmm.dll (Windows) hoặc UnityPlayer.dylib (macOS) cộng tệp dữ liệu, gỡ cài đặt trả lại Français (Canada). Dùng chung hoàn toàn với Trainer theo bất kỳ thứ tự cài nào.',
      tr_discoelysium: 'Gói proxy UnityPlayer.dylib bản macOS Universal (arm64 + x86_64) cho Disco Elysium: The Final Cut, dịch sẵn toàn bộ 854 mục giao diện, menu, tùy chọn, tạo nhân vật, 4 thuộc tính, 24 kỹ năng nội tâm, bảng nhân vật, HUD, nhật ký/túi đồ/tủ suy nghĩ, lưu/tải game, thông báo, mẹo chơi và báo giấy sang Tiếng Việt có dấu (ui_vi.tsv), tự động dựng phông Georgia + Arial Dynamic TextMeshPro SDF lúc chạy (đủ 134 dấu tiếng Việt, kiểm chứng HasCharacter 5/5) và hỗ trợ phím F10 / Cmd+Shift+V chuyển tức thì Tiếng Việt ↔ English. Tích hợp bộ nạp file .po / .tsv (>100.000 mục) tại thư mục Application Support/.../DiscoElysiumVI/custom/ để chép thêm bản dịch cốt truyện cộng đồng (~1 triệu từ như VNT93 / DiscoTranslator). Đã kiểm thử sống chung cùng Trainer macOS (4/4 hook, 962 lượt dịch giao diện, 4 lượt .po tùy chỉnh, gỡ sạch đúng SHA-256).',
      tr_moonlighter: 'Thêm Tiếng Việt làm ngôn ngữ thứ 14 của game, là mục cuối trong Options > Game > Language. Khoảng 3.370 đoạn chữ của game được dịch (menu, tùy chọn, hướng dẫn, vật phẩm, công thức, bestiary, nhiệm vụ, người dân thị trấn, ghi chú, kết thúc, và chữ của DLC Wanderer và bản mobile); hai đoạn credits và mọi đoạn chưa có bản dịch vẫn là tiếng Anh. Font pixel Fairfax có sẵn của game được dùng (nó có đủ chữ cái tiếng Việt), nên giao diện vẫn giống bản gốc, và gói không kèm font nào. Không sửa file game nào: một plugin BepInEx 5 thêm ngôn ngữ vào bộ nhớ và đọc vi.tsv nằm cạnh nó. Trình cài chỉ nhận bản GOG 1.14.37.14, và Uninstall.bat đặt lại ngôn ngữ đã lưu về English sau khi sao lưu options.ini có kiểm tra hash. Đã thấy trong game (bản sao dev): danh sách ngôn ngữ có Tiếng Việt, menu chính sau khi khởi động lại, dấu thanh, chữ intro, màn hình tải, phòng hầm ngục đầu tiên và HUD, Options (Game, Graphics, Sound, Controls), một căn nhà trong thị trấn và túi đồ. CHƯA thấy: cửa hàng và bảng giá, nhiệm vụ và bảng thị trấn, bestiary, ghi chú của Pete, truyện của Zenon, hội thoại của người dân, nâng cấp thương nhân, công thức và phù phép, kết thúc và credits, menu tạm dừng, game-over, và chữ của DLC và bản mobile. 39 đoạn dài hơn gợi ý độ dài của game, và chữ vẽ trong hình (logo, biển hiệu) vẫn là tiếng Anh. Bản dịch có hỗ trợ máy, chưa có người Việt bản ngữ đọc lại. Dùng chung được với trainer (cùng một bộ nạp BepInEx), cài theo thứ tự nào cũng được.',
      tr_berserkboy: 'Đặt Tiếng Việt vào chỗ của ngôn ngữ Tiếng Trung giản thể: game không có chỗ trống cho ngôn ngữ mới và danh sách ngôn ngữ nằm trong file exe, nên khi cài gói này sẽ không còn Tiếng Trung giản thể. Uninstall.bat đem nó trở lại (có kiểm tra hash; đã thử trong sandbox). Khoảng 1.450 đoạn chữ của game được dịch (menu, tùy chọn, cửa hàng, hướng dẫn, hội thoại, credit). Font tiếng Việt mới được nhúng vào ảnh font của game (Noto Sans, Saira Semi Condensed và Chakra Petch, SIL OFL 1.1, giấy phép nằm trong gói). File exe không bị đổi. Bốn file thay đổi: data.win (một bản vá xdelta nhỏ cho bảng font và mục texture; file nặng khoảng 1 GB), loc_all.csv và hai texture font. Trình cài chỉ nhận bản GOG 1.0.6 và kiểm tra từng file bằng SHA-256. Cách bật: ở màn hình chọn ngôn ngữ lần đầu, từ English bấm Left hai lần rồi Enter. Sau đó: Options > LANGUAGE, bấm Enter, bấm Left một lần từ Italiano, rồi Enter. Lựa chọn được lưu lại. Game chạy được mà không cần GOG Galaxy. Đã thấy trong game (bản sao thử): màn hình ngôn ngữ, menu chính, tùy chọn, menu dữ liệu, cảnh phim mở đầu và vài đoạn mở màn, hộp thoại bỏ qua cảnh phim, menu tạm dừng và dấu thanh. CHƯA thấy: màn hình chọn màn chơi (font của nó được dời chỗ trong data.win), cửa hàng, bảng hướng dẫn, boss và hội thoại boss, lời NPC ở khu trung tâm, credits, menu gán phím. Khung hẹp (ví dụ chữ cửa hàng) vẫn có thể cắt một từ. Verify / Repair của GOG hoặc bản cập nhật game sẽ khôi phục file gốc: hãy chạy lại Install.bat. Bản dịch có hỗ trợ máy, chưa có người Việt bản ngữ đọc lại. Dùng chung được với trainer, cài theo thứ tự nào cũng được.',
      tr_midnightfightexpress: 'Thêm Tiếng Việt làm ngôn ngữ phụ: mục thứ 10, sau Portuguese (Brazil). Không sửa file game nào và không xóa ngôn ngữ nào. Gói gồm một winmm.dll proxy (5 hook vào LocalizationManager của game) và một tệp văn bản MFEVietnamese\strings_vi.tsv với 3.189 khóa (3.103 khóa đã dịch; 77 chuỗi trống trong bản tiếng Anh vẫn để trống). Khóa nào thiếu thì dùng lại bản tiếng Anh. Tên nhân vật và thương hiệu giữ nguyên tiếng Anh. Bản hỗ trợ: GOG 1.021 (GameAssembly.dll SHA-256 680D78DD...E9C2). Với bản khác, DLL không làm gì và trình cài dừng lại. Cách bật: mở game, vào Settings > Language (đang là English) rồi bấm Left một lần để tới Tiếng Việt. Gói đã được cài vào thư mục game thật và mở game một lần: cả 5 hook chạy, menu chính và danh sách ngôn ngữ hiện bằng tiếng Việt, dấu thanh đúng và không có ô trống. Đã thấy trong một bản sao thử của game: menu chính, cài đặt, hộp thoại game mới, màn chọn độ khó, hội thoại (thẻ chữ đậm và màu hoạt động, tên người nói vẫn là tiếng Anh), gợi ý ở hideout và menu tạm dừng. CHƯA thấy: HUD khi chiến đấu, các màn kỹ năng, bảng tổng kết màn chơi, credits, phần lớn trong 3.189 chuỗi, chuỗi dài trong bảng hideout và kỹ năng, và việc mở game sau khi gỡ gói trong lúc đang lưu tiếng Việt. Hãy chuyển game về English (Settings > Language) trước khi gỡ, vì game lưu lựa chọn ngôn ngữ. Dùng chung được với trainer, cài theo thứ tự nào cũng được. Bản dịch có hỗ trợ máy, chưa có người Việt bản ngữ đọc lại.',
      tr_meganoid: 'Chữ tiếng Việt cho Meganoid 2017 (GOG v2.2.3). Game không có menu ngôn ngữ: cài gói xong là game hiện tiếng Việt, và F11 chuyển qua lại giữa tiếng Việt và tiếng Anh bất cứ lúc nào (lựa chọn được nhớ cho lần mở sau). Gói chỉ có một tệp, MeganoidVI.jar, đặt ở đầu classPath trong app\Meganoid.json; Meganoid.exe, Meganoid.jar và runtime\ không bị sửa và mainClass giữ nguyên. Phông pixel của game không có chữ có dấu, nên gói thêm 67 chữ hoa tiếng Việt (A, E, I, O, U, Y đủ dấu và Đ) được tạo bằng script từ chính các ký tự của game. Game chỉ vẽ chữ hoa. Bảng dịch: 372 chuỗi và 14 quy tắc ký tự đại diện, khoảng 2.640 từ tiếng Anh; chuỗi nào thiếu thì hiện tiếng Anh. Đã thấy trong game: dòng nhắc ở màn hình chính, tùy chọn, thống kê, cài đặt, cài phím, vài dòng đầu của credits, hội thoại mở đầu, gợi ý trong game, trang nhặt vật phẩm, danh sách cơ sở dữ liệu và một trang vật phẩm, màn hình kết thúc, và F11 sang tiếng Anh rồi về lại. Trong thư mục game thật có cài trainer, màn hình chính tiếng Việt và menu F9 của trainer đều hiện trong cùng một game. CHƯA thấy: lời nhắc ở cửa hàng và máy nhân bản, trạm hack, văn bản chuyển thế giới, cài tay cầm, bảng điểm cao, nạp game, và các trang cơ sở dữ liệu thực thể và thế giới (đã dịch và chỉ kiểm tra bằng script). Chữ nằm trong hình (logo, biển HACK, hình màn chơi) và menu trainer vẫn là tiếng Anh. Dòng có dấu cao hơn 1 đến 2 pixel nên vài đoạn dài có thể xuống thêm một dòng. Dùng chung được với trainer theo thứ tự cài nào cũng được (thử trong sandbox, 0 lỗi). Chỉ bản GOG v2.2.3 (Meganoid.jar SHA-256 84D888AB...C75738). GOG Galaxy sửa chữa hoặc cập nhật game sẽ trả app\Meganoid.json về bản gốc: hãy chạy lại Install.bat. Uninstall.bat đã thử trong sandbox, chưa thử trên thư mục game thật. Bản dịch có hỗ trợ máy, chưa có người Việt bản ngữ đọc lại.',
      tr_spacegrunts: 'Chữ tiếng Việt cho Space Grunts v1.7.5 (bản GOG, game id 1538951699). Game không có menu ngôn ngữ: cài gói xong là game hiện tiếng Việt, và F11 chuyển qua lại giữa tiếng Việt và tiếng Anh bất cứ lúc nào (lựa chọn được nhớ cho lần mở sau). Gói chỉ có một tệp, SpaceGruntsVI.jar, đặt ở đầu classPath trong config.json; spacegrunts.exe, spacegrunts.dat và jre\ không bị sửa và mainClass giữ nguyên. Phông pixel của game không có chữ có dấu, nên gói thêm 67 chữ hoa tiếng Việt (A, E, I, O, U, Y đủ dấu và Đ) được tạo bằng script từ chính các ký tự của game. Game chỉ vẽ chữ hoa. Bảng dịch: khoảng 530 chuỗi và 28 quy tắc cho chữ game tự ghép (số đếm, "bị ... giết", tên màn), khoảng 2.340 từ tiếng Anh; chuỗi nào thiếu thì hiện tiếng Anh. Đã thấy trong game: dòng nhắc ở màn hình chính, menu chính, menu game mới / hằng ngày, tùy chọn, cài phím, chọn nhân vật (tên, mô tả, nhãn kỹ năng), hội thoại mở đầu, khung hướng dẫn đầu tiên, kho đồ trống, màn bản đồ, menu tạm dừng, menu thống kê và dữ liệu, danh sách thẻ dữ liệu đã lưu, nhật ký căn cứ trống, và F11 sang tiếng Anh rồi về lại (trong menu và trong màn chơi). Trong thư mục game thật có cài trainer, menu tiếng Việt, menu F9 của trainer và F11 đều hiện trong cùng một game. CHƯA thấy: trang thẻ dữ liệu quái vật, mục nhật ký căn cứ, trang nâng cấp vũ khí và kỹ năng, trao đổi với người sống sót, màn CPU, thông báo nhặt vật phẩm, màn chết, bảng xếp hạng, trang thống kê, màn chơi hằng ngày, gợi ý cảm ứng và tay cầm (đã dịch và chỉ kiểm tra bằng script). Chữ nằm trong hình (logo, nhãn như "2 HIT", hình màn chơi) và menu trainer vẫn là tiếng Anh. Dòng có dấu cao hơn 1 pixel. Dùng chung được với trainer theo thứ tự cài nào cũng được (thử trong sandbox, 0 lỗi, cả với trình cài trainer thật). Chỉ bản GOG v1.7.5 (spacegrunts.dat SHA-256 BF9FFDD2...074016). GOG Galaxy sửa chữa hoặc cập nhật game sẽ trả config.json về bản gốc: hãy chạy lại Install.bat. Uninstall.bat đã thử trong sandbox, chưa thử trên thư mục game thật. Bản dịch có hỗ trợ máy, chưa có người Việt bản ngữ đọc lại.',
      tr_spacegrunts2: 'Chữ tiếng Việt cho Space Grunts II v2.0.1b (bản GOG, game id 1682258648). Game không có menu ngôn ngữ: cài gói xong là game hiện tiếng Việt, và F11 chuyển qua lại giữa tiếng Việt và tiếng Anh bất cứ lúc nào (lựa chọn được nhớ cho lần mở sau). Gói chỉ có một tệp, SpaceGrunts2VI.jar, đặt ở đầu classPath trong config.json; spacegrunts2.exe, spacegrunts2.dat và thư mục jre không bị sửa và mainClass giữ nguyên. Game vẽ chữ bằng phông TrueType không có chữ tiếng Việt, nên gói thay bốn tệp phông bằng Tiny5, một phông pixel (SIL Open Font License 1.1, Gissio) đã cắt đúng cỡ điểm ảnh; tệp giấy phép được giữ trong gói. Cả 444 mục chữ của game đều được dịch (399 mục có chữ, 45 mục trống trong bản gốc), cùng 199 câu viết sẵn trong mã và 9 quy tắc / 42 đoạn cho chữ game tự ghép (số đếm, dòng sát thương, thời gian chơi). Tên nhân vật và quái vật giữ tiếng Anh. Đã thấy trong game (bản sao thử, 1920x1080): hộp tin tức của game, màn hình chờ và menu chính, menu Chơi, chọn nhân vật, màn tùy chỉnh, các khung hướng dẫn đầu, giao diện trong màn và kho đồ trống, menu tạm dừng với danh sách thẻ và mô tả thẻ, một trận đấu thẻ, thống kê, menu và trang bộ bài của bách khoa, tùy chọn, trang đồ họa, cài đặt phím, trang đầu phần giới thiệu tác giả, và F11 sang tiếng Anh rồi về lại ở menu chính. Trong thư mục game thật có cài trainer, menu chính tiếng Việt, menu F9 của trainer và F11 đều hiện trong cùng một game. CHƯA thấy: màn game over và chết, bảng xếp hạng, ván hằng ngày, trang Nghiên cứu quái vật và Thực thể của bách khoa, trang âm thanh, cài đặt tay cầm và cảm ứng, các trang còn lại của phần giới thiệu, màn Steam / trực tuyến, các hướng dẫn và chương về sau, và F11 ngay trong màn chơi. Chữ nằm trong hình (logo, "Lvl" trên thẻ nhân vật, hình thẻ) và menu trainer vẫn là tiếng Anh. Chữ thẻ 5 px đọc được ở 1080p và nhỏ ở 720p. Dùng chung được với trainer theo thứ tự cài nào cũng được (thử trong sandbox, 0 lỗi, cả với trình cài trainer thật). Chỉ bản GOG v2.0.1b (spacegrunts2.dat SHA-256 0E32B249...DCCB27). GOG Galaxy sửa chữa hoặc cập nhật game sẽ trả config.json về bản gốc: hãy chạy lại Install.bat. Uninstall.bat đã thử trong sandbox, chưa thử trên thư mục game thật. Game tự hiện hộp đăng ký bản tin khi thoát; gói không đụng tới. Bản dịch có hỗ trợ máy, chưa có người Việt bản ngữ đọc lại.',
      tr_nadia: 'Chữ tiếng Việt cho Treasure of Nadia (bản GOG, versionId 25067903; game người lớn 18+). Một plugin (DrakeVI.js) cùng một bảng chữ thay chữ Anh bằng chữ Việt khi đang chơi. Không sửa file dữ liệu nào của game, nên file save không đổi. Phông GameFont được trỏ sang mplus-1m-regular.ttf, đã có sẵn trong game và đủ dấu tiếng Việt (gamefont.css gốc được giữ thành .orig). Gói dịch menu, tùy chọn, thuật ngữ hệ thống, tên vật phẩm, địa điểm, gợi ý, lựa chọn trả lời và hộp thoại: 8,025 từ Anh trong 1,332 dòng. Lời thoại cốt truyện vẫn là tiếng Anh trong gói này, cũng như chữ trong ảnh, giọng nói, video, tên nhân vật và vài tên mục menu và cửa hàng; dòng nào chưa có bản dịch sẽ hiện tiếng Anh. Đã thấy trên màn hình trong thư mục game thật (tiếng Việt): menu đầu (game mới, tiếp tục, tùy chọn, ủng hộ, credits), màn Tùy chọn đủ các dòng và ON/OFF, và câu hỏi đầu tiên với lựa chọn Có/Không. Các lần xem này làm với bản dựng trước khi vài dòng menu được bỏ khỏi bảng công khai. CHƯA thấy: điện thoại, gợi ý, màn vật phẩm, cửa hàng, chế tạo, bản đồ, credits, lưu và tải game, thư và nhật ký đổi phông (plugin đổi sang phông game), và dòng rất dài (hộp thoại phải mở trang thứ hai). Cài trước hay sau trainer đều được (kiểm tra trình cài trong sandbox: 32 trên 32, cũng chạy trên gói công khai cuối cùng). Uninstall.bat trả plugins.js và gamefont.css về y như cũ. GOG Galaxy sửa chữa sẽ khôi phục chúng: hãy chạy lại Install.bat. Bản dịch có máy hỗ trợ, chưa có người đọc soát.',
      tr_smurfs2: 'Chữ tiếng Việt cho The Smurfs 2 - The Prisoner of the Green Stone (bản GOG 1.03.01, Unreal Engine 4.27). Gói là một file pak bổ sung (pakchunk99-WindowsNoEditor_P.pak, 287 KB, không cần UE4SS) dịch đủ 2.764 dòng (2.397 chuỗi duy nhất) trong Game.locres (khe en) kèm font Be Vietnam Pro Bold (SIL OFL 1.1, 527 glyph dạng .ufont thô UE 4.27) hiển thị đầy đủ dấu thanh không lỗi ô vuông. Không sửa file .exe hay .pak gốc, không đụng tới file save. Giữ Options > Ngôn Ngữ ở Mặc Định (hoặc Tiếng Việt). Đã xem trực tiếp trong game thật cùng Trainer: màn hình chờ (Nhấn Space để Xì Trum!), menu chính (Chơi Mới, Tải, Đội Ngũ Thực Hiện, Thoát), chọn ô lưu, cài đặt & Ngôn ngữ (Trợ Năng, Điều Khiển, Hình Ảnh, Mặc Định, Đặt lại), màn hình tải Trái Tim Khu Rừng và hội thoại/nhiệm vụ trong L_01_Forest_Master. Vài nhãn cứng nằm ngoài Game.locres như "Options" và "Return" giữ nguyên tiếng Anh; cửa hàng nâng cấp, bách khoa và các chương sau chỉ kiểm tra bằng script check_chunk (0 lỗi), chưa mở từng màn. Bản dịch có máy hỗ trợ, chưa có người đọc soát. Dùng chung với Trainer theo thứ tự cài nào cũng được.',
      tr_spelunky: 'Chữ tiếng Việt cho Spelunky HD (bản GOG gog-9; Spelunky.exe SHA-256 F2C2D430...BE29). Tiếng Việt thay chỗ tiếng Ý: trong Settings > Language hãy chọn lá cờ thứ ba, nay là cờ đỏ sao vàng (tên ngôn ngữ là hình ảnh nên lá cờ là nhãn duy nhất). Hoặc đặt Language: thành 2 trong Data\\config.txt. Khi cài gói thì không còn tiếng Ý; Uninstall.bat trả lại đúng từng byte. Toàn bộ 1.259 dòng chữ của game đã được dịch, trừ 26 tên chủ tiệm giữ nguyên (đã dịch 1.233 dòng). Chữ nằm trong hình ảnh (logo, một số hình menu) vẫn là tiếng Anh. Đã thêm 102 chữ cái mới vào ba phông bitmap của game (fontmain, fonthud, fontkid); các chữ cũ không đổi. Game đọc chữ theo từng byte, nên gói sửa 48 byte của Spelunky.exe: chỉ tệp Ý / Việt được đọc theo UTF-8, còn tiếng Pháp, Đức, Tây Ban Nha và Anh đọc như cũ. Exe gốc được giữ thành Spelunky.exe.VANILLA nên Uninstall.bat có thể khôi phục. Gói còn đổi Data\\Localization\\italian.pct, Data\\Textures\\alltex.wad (nối thêm 4 hình ở cuối), alltex.wad.wix, fontmain.fnt, fonthud.fnt và fontkid.fnt, mỗi tệp đều có bản sao lưu *.VANILLA. Gói không đụng tới dinput8.dll và SpelunkyTrainer.*. Đã thấy trong game (bản sao thử, 1280x720): màn hình chờ, menu chính, trợ giúp, Settings với lá cờ đỏ, chọn nhân vật, thông báo nhặt đồ, các trang nhật ký và tiêu đề hướng dẫn với đủ dấu. Một lần mở game ở thư mục thật: truyện giới thiệu và menu chính bằng tiếng Việt. 22 trên 22 kiểm tra của trình cài đạt, cả khi có trainer theo hai thứ tự. CHƯA thấy: menu tạm dừng, cửa hàng, màn chết, các trang nhật ký về sau, phông chữ trẻ em trong game, chữ của 5 thế giới còn lại, màn nhiều người chơi và menu tay cầm. Chữ đã được dịch và qua các kiểm tra bằng script, nhưng chưa ai xem trên màn hình. Chỉ bản GOG gog-9 (trình cài từ chối exe khác; bản Steam không được hỗ trợ). GOG Galaxy Verify / Repair sẽ gỡ gói này: hãy chạy lại Install.bat. Bản dịch có hỗ trợ máy, chưa có người Việt bản ngữ đọc lại.',
      tr_duckparadox: 'Thêm TIẾNG VIỆT làm ngôn ngữ thứ 11 (chỉ mục 10) trong TÙY CHỌN > NGÔN NGỮ cho Duck Paradox (bản GOG 1.0.0.2, gameId 1816031813, Unity 2021.1.12f1 Mono). Không sửa bất kỳ file gốc nào của game: plugin BepInEx 5 (DuckParadoxVietnamese.dll) nạp toàn bộ 315 khóa dịch từ LanguageDictionary (sharedassets0.assets) và dựng font TextMeshPro SDF Be Vietnam Pro Bold (SIL OFL 1.1, 527 glyph) lúc chạy, tự động chuyển sang Tiếng Việt trong lần đầu mở game và đặt lại PlayerPrefs Lang >= 10 về Tiếng Anh (0) khi gỡ. Đã kiểm chứng chụp màn hình trực tiếp cùng Trainer trên Menu chính, Tùy chọn (khắc phục gọn nhãn Âm Thanh FX), Hub, màn World 1 & thẻ nâng cấp, chế độ Survival và màn Boss (EL REY PATOTECA / Sẵn sàng!). Hình ảnh logo gốc và các tên riêng/chơi chữ giữ nguyên; dùng chung ổn định với Trainer theo bất kỳ thứ tự cài đặt nào.',
      tr_framed: 'Việt hóa giao diện cho FRAMED Collection (bản GOG buildId 59864470185306663, gameId 1974250642) qua cơ chế nạp mod gốc của engine (../assets/mod/ được hàm Win32File::ResolveFilePath ưu tiên nạp trước ../assets/<ngôn ngữ>/): gồm 36 ảnh PNG vẽ bằng font Be Vietnam Pro Bold (giấy phép SIL OFL 1.1) cho Màn hình chính Bộ sưu tập, Cài đặt, Hộp thoại xác nhận thoát, Tiêu đề chọn màn và Sơ đồ điều khiển PC. Không sửa bất kỳ file EXE, DLL hay gói dữ liệu gốc nào và hoàn toàn độc lập với Trainer (version.dll), cài/gỡ theo mọi thứ tự. Đã kiểm chứng ảnh chụp 1920x1080 trực tiếp cùng Trainer trên Màn hình chính Bộ sưu tập (BỘ SƯU TẬP FRAMED), Cài đặt (CỬA SỔ, ÂM THANH, ĐIỀU KHIỂN, ĐẶT LẠI TIẾN TRÌNH), Chọn màn FRAMED 1 và màn chơi FRAMED 1 & 2; ảnh settings\\controls_pc.png (2880x1620) đã kiểm tra qua bản dựng controls_preview.png và nằm sẵn trong payload\\assets\\mod\\ui\\settings\\ (lần bấm tự động vào Cài đặt khi test chưa chuyển sang màn Điều khiển).',
      tr_symphonia: 'Plugin BepInEx 5 thêm Tiếng Việt (vị trí thứ 3, chỉ mục 2) vào Cài đặt > Ngôn ngữ cho Symphonia (bản GOG V1.0, gameId 2069516170, buildId 54533854502806685, Unity 2019.1.8 Mono) mà không sửa bất kỳ file gốc nào của game. Dịch đủ 52 khóa LocalizationData, 5 biển khu vực PlaceIndicationData, 5 cấp danh hiệu Mảnh Nhạc và nhãn Bật/Tắt; tự thay font BASKVILL (thiếu 18 dấu tiếng Việt) bằng font serif hệ thống Palatino Linotype lúc chạy, nới khung chữ/chấm chọn và nạp sơ đồ điều khiển UI_ControlsVI_XBox.png (1920x1080) an toàn. Dùng chung lõi BepInEx với Trainer theo bất kỳ thứ tự cài/gỡ nào; Uninstall.bat đặt lại PlayerPrefs Language >= 2 về Tiếng Anh (0). Đã kiểm chứng chụp ảnh trực tiếp trên Menu Chính, Cài Đặt, Điều Khiển, Ghi Công, Tạm Dừng và Màn Mảnh Nhạc (153 / 200); PlaceIndication & cảnh roll credit cuối game kiểm qua hook; logo game và UI_CreditNames vẽ sẵn giữ nguyên; bản dịch có máy hỗ trợ.',
      tr_scourgebringer: 'Gói Việt hóa thay ô ngôn ngữ Ý bằng Tiếng Việt: toàn bộ 1.268 mục chữ, cùng 23 nhãn giao diện vẽ sẵn trong common_2.xnb (font pixel tiếng Việt riêng khớp tuyệt đối từng khung sprite gốc), 9 nhãn sơ đồ điều khiển trong common_3.xnb (BẮN dùng font pixel) và 11 nhãn lớp phản hồi F1 trong feedback.xnb; settings.ini được chuyển sang font nét cao. Không sửa exe, DLL hay tệp lưu; Uninstall.bat khôi phục bản gốc từ bản sao lưu .VANILLA. Ảnh chụp trực tiếp bản GDI cũ xác nhận chữ catalog trong Cài đặt hiển thị tốt nhưng phát hiện cắt chữ ở menu; bản sửa font pixel đã pass 51/51 test gói và 11/11 test trình cài, chờ chụp lại trực tiếp sau khi cấp quyền Epic OAuth. Bản dịch có hỗ trợ máy, chưa có người Việt bản ngữ đọc lại.',
      tech_title: 'Kiến trúc dịch ngược',
      tech_desc: 'Vì sao trainer của Drake an toàn, không phá hủy dữ liệu và 100% di động',
      tech1: 'Chèn qua <code>winhttp.dll</code> của Windows trước khi Mono khởi tạo. Áp dụng các hook IL trong bộ nhớ khi chạy, không sửa đổi vĩnh viễn file gốc của game.',
      tech2_h: 'DLL proxy gốc & ImGui',
      tech2: 'Proxy các hàm export của hệ thống (<code>version.dll</code>, <code>winmm.dll</code>, <code>xinput1_3.dll</code>). Hook <code>Present</code> của DirectX 11 để vẽ HUD Dear ImGui tăng tốc phần cứng đầy đủ.',
      tech3_h: 'Chèn trước classpath của ClassLoader',
      tech3: 'Trong các game Java dùng Packr, JAR tùy chỉnh của chúng tôi được chèn vào đầu classpath của <code>URLClassLoader</code> qua <code>config.json</code>, nên các lớp đã vá được nạp trước và các file DAT vẫn nguyên vẹn 100%.',
      tech4_h: 'Hoàn tác sạch & sao lưu',
      tech4: 'Mỗi trình cài đặt tự động sao lưu file gốc nguyên bản với đuôi <code>.VANILLA</code>. Nhấp đúp <code>Uninstall.bat</code> sẽ khôi phục ngay trạng thái gốc.',
      modal_hotkeys_h: '🎮 Phím tắt & điều khiển trainer',
      modal_th_key: 'Phím tắt',
      modal_th_effect: 'Tính năng / Hiệu ứng trong game',
      modal_install_h: '⚡ Cách cài đặt & sử dụng',
      step1: 'Tải file ZIP di động bằng nút bên dưới.',
      step2: 'Giải nén thư mục vào bất kỳ đâu trên máy.',
      step3: 'Nhấp đúp <code>Install.bat</code> (hoặc nhấp chuột phải <code>install.ps1</code> → <strong>Run with PowerShell</strong> / Chạy bằng PowerShell).',
      step4: 'Mở game và dùng các phím tắt ở trên.',
      uninstall_note: '💡 <strong>Để gỡ cài đặt:</strong> nhấp đúp <code>Uninstall.bat</code>. File game gốc của bạn sẽ được khôi phục sạch sẽ.',
      modal_download: '⬇️ Tải ZIP độc lập',
      modal_source: '📂 Xem mã nguồn trên GitHub',
      web_h: '🌐 Tìm game bất kỳ trên web',
      web_p: 'Nhập tên game để tìm trên Google, Steam Store, PCGamingWiki hoặc yêu cầu trainer riêng:',
      web_ph: 'ví dụ: Hollow Knight, Elden Ring, Blasphemous...',
      footer_desc: 'Bộ lưu giữ trainer game tuyển chọn • Mã nguồn mở (AGPL-3.0)',
      footer_repo: 'Kho mã GitHub',
      footer_releases: 'Bản phát hành & tải xuống',
      footer_docs: 'Tài liệu dịch ngược',
      footer_issue: 'Báo lỗi / yêu cầu game',
      // used by JavaScript
      badge_vi: 'Bản Việt hóa',
      btn_details: 'Điều khiển & thông tin',
      btn_download: 'Tải ZIP',
      no_results: 'Không có kết quả',
      web_google: (q) => `🔍 Tìm "${q} trainer" trên Google`,
      web_steam: (q) => `🎮 Tìm "${q}" trên Steam Store`,
      web_pcgw: (q) => `📖 Tìm "${q}" trên PCGamingWiki`,
      web_req: (q) => `💡 Yêu cầu trainer "${q}" trên GitHub`,
      issue_title: 'Yêu cầu trainer',
      issue_body: (q) => 'Tên game: ' + q + '\nNền tảng: Steam / Epic / GOG\nEngine:\nTính năng mong muốn:\n',
      info_h: 'Thông tin game và kiểm thử',
      info_store: 'Cửa hàng',
      info_store_tested: 'Đã thử trên',
      info_steam: 'Trang cửa hàng Steam',
      info_build: 'Bản game',
      info_tested: 'Đã thử / chưa thử',
      info_warn: 'Cần biết',
      pack_h: 'Bản Việt hóa',
      pack_dl: 'Tải bản Việt hóa (.zip) →',
      uninstall_lbl: 'Để gỡ cài đặt:',
      tag_vi_labels: {
        'Has Translation': 'Có bản dịch', 'Turn-Based': 'Theo lượt', 'Adventure': 'Phiêu lưu',
        'Puzzle': 'Giải đố', 'Atmospheric': 'Đậm không khí', 'Surreal': 'Siêu thực',
        'Mythology': 'Thần thoại', 'Musical': 'Âm nhạc', 'Cosmic Horror': 'Kinh dị vũ trụ',
        'Dungeon Crawler': 'Khám phá hầm ngục', 'Racing-Combat': 'Đua xe chiến đấu',
        'Stealth-Action': 'Hành động lén lút', 'Action-Adventure': 'Hành động phiêu lưu',
        'Spellcasting': 'Phép thuật', 'Deckbuilder': 'Xây bộ bài', 'Action': 'Hành động',
        'Platformer': 'Đi cảnh', 'Run-and-Gun': 'Vừa chạy vừa bắn', 'Retro': 'Hoài cổ',
        'Dungeon': 'Hầm ngục', 'Roguelike': 'Roguelike', 'Souls-like': 'Souls-like', 'Auto-Battler': 'Tự động chiến đấu', 'Strategy': 'Chiến thuật', 'In-Game Menu': 'Menu trong game',
        'Detective': 'Trinh thám', 'RPG': 'Nhập vai', 'JRPG': 'Nhập vai Nhật Bản', 'Time Travel': 'Du hành thời gian'
      }
    },
    en: {
      badge_vi: 'VI Pack',
      btn_details: 'Controls & Info',
      btn_download: 'Download ZIP',
      no_results: 'No results',
      web_google: (q) => `🔍 Search Google for "${q} trainer"`,
      web_steam: (q) => `🎮 Search Steam Store for "${q}"`,
      web_pcgw: (q) => `📖 Search PCGamingWiki for "${q}"`,
      web_req: (q) => `💡 Request "${q}" Trainer on GitHub`,
      issue_title: 'Trainer Request',
      issue_body: (q) => 'Game Name: ' + q + '\nPlatform: Steam / Epic / GOG\nEngine:\nDesired Features:\n',
      info_h: 'Game & test information',
      info_store: 'Store',
      info_store_tested: 'Tested on',
      info_steam: 'Steam store page',
      info_build: 'Game build',
      info_tested: 'Tested / not tested',
      info_warn: 'Good to know',
      pack_h: 'Vietnamese language pack',
      pack_dl: 'Download VI pack (.zip) →',
      uninstall_lbl: 'To uninstall:',
      tag_vi_labels: {}
    }
  };

  function t(key) {
    const own = STR[lang][key];
    if (own !== undefined) return own;
    return STR.en[key];
  }

  // Pick the Vietnamese field when the page is in Vietnamese and the field exists
  function pick(obj, field) {
    if (lang === 'vi') {
      const v = obj[field + '_vi'];
      if (v !== undefined && v !== null && v !== '') return v;
    }
    return obj[field];
  }

  function tagLabel(tag) {
    return (lang === 'vi' && STR.vi.tag_vi_labels[tag]) || tag;
  }

  // ---------------------------------------------------------------------------
  // DOM elements (count spans are re-created when static text is translated,
  // so they are looked up again after every language change)
  // ---------------------------------------------------------------------------
  const cardsGrid = document.getElementById('cards-grid');
  const searchInput = document.getElementById('search-input');
  const clearSearchBtn = document.getElementById('clear-search');
  const filterChips = document.querySelectorAll('.chip');
  const noMatchCard = document.getElementById('no-match-card');
  const btnSearchGoogle = document.getElementById('btn-search-google');
  const btnSearchSteam = document.getElementById('btn-search-steam');
  const btnSearchPcgw = document.getElementById('btn-search-pcgw');
  const btnRequestIssue = document.getElementById('btn-request-issue');

  // Detail Modal Elements
  const detailModal = document.getElementById('detail-modal');
  const modalClose = document.getElementById('modal-close');
  const modalImg = document.getElementById('modal-img');
  const modalTitle = document.getElementById('modal-title');
  const modalMeta = document.getElementById('modal-meta');
  const modalTags = document.getElementById('modal-tags');
  const modalDesc = document.getElementById('modal-desc');
  const modalHotkeysTbody = document.getElementById('modal-hotkeys-tbody');
  const modalDownloadBtn = document.getElementById('modal-download-btn');
  const modalGithubBtn = document.getElementById('modal-github-btn');
  const modalInfo = document.getElementById('modal-info');

  // Web Search Modal Elements
  const webSearchModal = document.getElementById('web-search-modal');
  const btnWebSearchModal = document.getElementById('btn-web-search-modal');
  const webModalClose = document.getElementById('web-modal-close');
  const webSearchInput = document.getElementById('web-search-input');
  const modalBtnGoogle = document.getElementById('modal-btn-google');
  const modalBtnSteam = document.getElementById('modal-btn-steam');
  const modalBtnPcgw = document.getElementById('modal-btn-pcgw');
  const modalBtnReq = document.getElementById('modal-btn-req');

  function byId(id) { return document.getElementById(id); }
  function setText(id, value) { const el = byId(id); if (el) el.textContent = value; }

  function setCounts(filteredCount) {
    const count = allTrainers.length;
    ['total-count', 'total-count-nav', 'count-all', 'hero-count'].forEach(id => setText(id, count));
    setText('filtered-count', filteredCount === undefined ? count : filteredCount);
    const transCount = document.querySelectorAll('.trans-card').length;
    ['trans-count-nav', 'trans-count-chip', 'trans-count-desc'].forEach(id => setText(id, transCount));
  }

  // Translate the static page text. English originals are remembered the first time.
  function applyStaticText() {
    document.documentElement.lang = lang;
    const meta = document.querySelector('meta[name="description"]');
    if (!document.documentElement.dataset.enTitle) {
      document.documentElement.dataset.enTitle = document.title;
      document.documentElement.dataset.enDesc = meta ? meta.getAttribute('content') : '';
    }
    document.title = lang === 'vi' ? STR.vi.page_title : document.documentElement.dataset.enTitle;
    if (meta) meta.setAttribute('content', lang === 'vi' ? STR.vi.meta_desc : document.documentElement.dataset.enDesc);

    document.querySelectorAll('[data-i18n]').forEach(el => {
      if (el.dataset.en === undefined) el.dataset.en = el.textContent;
      const v = lang === 'vi' ? STR.vi[el.dataset.i18n] : undefined;
      el.textContent = v !== undefined ? v : el.dataset.en;
    });
    document.querySelectorAll('[data-i18n-html]').forEach(el => {
      if (el.dataset.en === undefined) el.dataset.en = el.innerHTML;
      const v = lang === 'vi' ? STR.vi[el.dataset.i18nHtml] : undefined;
      el.innerHTML = v !== undefined ? v : el.dataset.en;
    });
    document.querySelectorAll('[data-i18n-ph]').forEach(el => {
      if (el.dataset.en === undefined) el.dataset.en = el.getAttribute('placeholder') || '';
      const v = lang === 'vi' ? STR.vi[el.dataset.i18nPh] : undefined;
      el.setAttribute('placeholder', v !== undefined ? v : el.dataset.en);
    });
    document.querySelectorAll('[data-i18n-title]').forEach(el => {
      if (el.dataset.en === undefined) el.dataset.en = el.getAttribute('title') || '';
      const v = lang === 'vi' ? STR.vi[el.dataset.i18nTitle] : undefined;
      el.setAttribute('title', v !== undefined ? v : el.dataset.en);
    });
    document.querySelectorAll('.lang-btn').forEach(btn => {
      const on = btn.dataset.lang === lang;
      btn.classList.toggle('active', on);
      btn.setAttribute('aria-pressed', on ? 'true' : 'false');
    });
  }

  function setLang(newLang) {
    if (LANGS.indexOf(newLang) === -1 || newLang === lang) return;
    lang = newLang;
    saveLang(lang);
    applyStaticText();
    refreshDynamicText();
  }

  function refreshDynamicText() {
    setCounts(allTrainers.length ? undefined : 0);
    if (allTrainers.length) filterAndRender();
    if (currentTrainer && !detailModal.classList.contains('hidden')) openModal(currentTrainer);
    updateWebModalActions();
    if (!noMatchCard.classList.contains('hidden')) updateNoMatchLinks(currentQuery);
  }

  // Apply the language to the static HTML right away (script is at the end of <body>)
  applyStaticText();
  document.querySelectorAll('.lang-btn').forEach(btn => {
    btn.addEventListener('click', () => setLang(btn.dataset.lang));
  });

  // Initialize
  async function init() {
    try {
      const res = await fetch('data/trainers.json');
      if (!res.ok) throw new Error('Network error');
      allTrainers = await res.json();
    } catch (e) {
      console.warn('Loading fallback data...', e);
      allTrainers = getFallbackData();
    }

    setCounts();
    renderCards(allTrainers);
    attachEvents();
    updateWebModalActions();
  }

  // Render cards
  function renderCards(trainers) {
    cardsGrid.innerHTML = '';

    if (trainers.length === 0) {
      noMatchCard.classList.remove('hidden');
      setText('no-match-query', currentQuery || t('no_results'));
      updateNoMatchLinks(currentQuery);
      setText('filtered-count', '0');
      return;
    }

    noMatchCard.classList.add('hidden');
    setText('filtered-count', trainers.length);

    trainers.forEach(trainer => {
      const card = document.createElement('div');
      card.className = 'game-card';

      const previewFeatures = pick(trainer, 'features').slice(0, 3).map(f => `
        <li class="card-feature-item">
          <svg width="14" height="14" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.5"><polyline points="20 6 9 17 4 12"></polyline></svg>
          <span>${escapeHtml(f)}</span>
        </li>
      `).join('');

      card.innerHTML = `
        <div class="card-img-wrapper">
          <img src="${trainer.thumbnail}" alt="${escapeHtml(trainer.title)}" class="card-img" loading="lazy" onerror="this.src='data:image/svg+xml,<svg xmlns=%22http://www.w3.org/2000/svg%22 viewBox=%220 0 460 215%22><rect width=%22100%%22 height=%22100%%22 fill=%22%23111827%22/><text x=%2250%%22 y=%2250%%22 dominant-baseline=%22middle%22 text-anchor=%22middle%22 fill=%22%2338bdf8%22 font-family=%22sans-serif%22 font-size=%2222%22 font-weight=%22bold%22>${encodeURIComponent(trainer.title)}</text></svg>'">
          <div class="card-badges">
            <span class="badge-engine">${escapeHtml(trainer.engine)}</span>
            ${trainer.hasTranslation ? `<span class="badge-vi">${escapeHtml(t('badge_vi'))}</span>` : ''}
          </div>
        </div>
        <div class="card-content">
          <div class="card-title-row">
            <h3 class="card-title">${escapeHtml(trainer.title)}</h3>
            <span class="card-version">${escapeHtml(trainer.version)}</span>
          </div>
          <ul class="card-features-list">
            ${previewFeatures}
          </ul>
          <div class="card-actions">
            <button class="btn-card-secondary btn-details" data-id="${trainer.id}">${escapeHtml(t('btn_details'))}</button>
            <a href="${trainer.downloadUrl}" target="_blank" class="btn-card-primary">${escapeHtml(t('btn_download'))}</a>
          </div>
        </div>
      `;

      card.querySelector('.btn-details').addEventListener('click', () => openModal(trainer));
      cardsGrid.appendChild(card);
    });
  }

  // Filter & Search logic (searches both languages, whatever the page language is)
  function filterAndRender() {
    const q = currentQuery.trim().toLowerCase();
    const has = (s) => typeof s === 'string' && s.toLowerCase().includes(q);

    const filtered = allTrainers.filter(tr => {
      // Category filter
      let matchesFilter = true;
      if (currentFilter !== 'all') {
        if (currentFilter === 'Has Translation') {
          matchesFilter = tr.hasTranslation;
        } else {
          matchesFilter = tr.engine.toLowerCase().includes(currentFilter.toLowerCase()) ||
                          tr.tags.some(tag => tag.toLowerCase().includes(currentFilter.toLowerCase()));
        }
      }

      if (!matchesFilter) return false;

      // Text query
      if (!q) return true;

      return has(tr.title) || has(tr.engine) || has(tr.injection) ||
             tr.tags.some(has) ||
             tr.features.some(has) || (tr.features_vi || []).some(has) ||
             has(tr.description) || has(tr.description_vi) ||
             tr.hotkeys.some(h => has(h.key) || has(h.key_vi) || has(h.effect) || has(h.effect_vi));
    });

    renderCards(filtered);
  }

  // Update fallback web search links
  function updateNoMatchLinks(query) {
    const enc = encodeURIComponent(query + ' trainer');
    const encGame = encodeURIComponent(query);
    btnSearchGoogle.href = `https://www.google.com/search?q=${enc}`;
    btnSearchSteam.href = `https://store.steampowered.com/search/?term=${encGame}`;
    btnSearchPcgw.href = `https://www.pcgamingwiki.com/w/index.php?search=${encGame}`;
    btnRequestIssue.href = issueUrl(query);
  }

  function issueUrl(q) {
    return `https://github.com/drak905/Drake-Trainer/issues/new?title=${encodeURIComponent('[' + t('issue_title') + '] ' + q)}&body=${encodeURIComponent(t('issue_body')(q))}`;
  }

  function liHtml(s) { return '<li>' + escapeHtml(s) + '</li>'; }

  // Store, build, tested / not tested, warnings and the Vietnamese pack (all from data/trainers.json)
  function renderInfo(trainer) {
    const rows = [];
    const store = [];
    if (trainer.store) store.push(escapeHtml(t('info_store_tested')) + ' <strong>' + escapeHtml(trainer.store) + '</strong>');
    if (trainer.steamUrl) store.push('<a href="' + escapeHtml(trainer.steamUrl) + '" target="_blank" rel="noopener">' + escapeHtml(t('info_steam')) + ' ↗</a>');
    if (store.length) rows.push([t('info_store'), store.join(' · ')]);
    const build = pick(trainer, 'gameBuild');
    if (build) rows.push([t('info_build'), escapeHtml(build)]);
    const tested = pick(trainer, 'tested');
    if (tested) rows.push([t('info_tested'), escapeHtml(tested)]);
    let body = '';
    if (rows.length) {
      body += '<div class="info-grid">' + rows.map(r => '<div class="info-label">' + escapeHtml(r[0]) + '</div><div class="info-value">' + r[1] + '</div>').join('') + '</div>';
    }
    const warns = pick(trainer, 'warnings');
    if (warns && warns.length) {
      body += '<h4 class="info-sub">' + escapeHtml(t('info_warn')) + '</h4><ul class="info-list">' + warns.map(liHtml).join('') + '</ul>';
    }
    let html = body ? '<div class="modal-section"><h3>ℹ️ ' + escapeHtml(t('info_h')) + '</h3>' + body + '</div>' : '';
    if (trainer.pack) {
      const ver = trainer.pack.version ? ' ' + escapeHtml(trainer.pack.version) : '';
      html += '<div class="modal-section"><h3>🇻🇳 ' + escapeHtml(t('pack_h')) + ver + '</h3>' +
        '<p class="info-pack-text">' + escapeHtml(pick(trainer.pack, 'summary')) + '</p>' +
        '<a class="btn-card-primary info-pack-link" href="' + escapeHtml(trainer.pack.url) + '" target="_blank" rel="noopener">' + escapeHtml(t('pack_dl')) + '</a></div>';
    }
    modalInfo.innerHTML = html;
  }

  // Games that do not use Install.bat (Cheat Engine tables, scripts, xdelta patches) carry their own steps
  function renderInstall(trainer) {
    const steps = pick(trainer, 'install');
    const un = pick(trainer, 'uninstall');
    const custom = Array.isArray(steps) && steps.length > 0;
    byId('modal-steps-default').classList.toggle('hidden', custom);
    byId('modal-steps-custom').classList.toggle('hidden', !custom);
    byId('modal-steps-custom').innerHTML = custom ? steps.map(liHtml).join('') : '';
    byId('modal-uninstall-default').classList.toggle('hidden', !!un);
    const cu = byId('modal-uninstall-custom');
    cu.classList.toggle('hidden', !un);
    cu.innerHTML = un ? '💡 <strong>' + escapeHtml(t('uninstall_lbl')) + '</strong> ' + escapeHtml(un) : '';
  }

  // Open detail modal
  function openModal(trainer) {
    currentTrainer = trainer;
    modalImg.src = trainer.thumbnail;
    modalImg.alt = trainer.title;
    modalTitle.textContent = trainer.title;
    modalMeta.textContent = `${trainer.engine} • ${trainer.injection} • ${trainer.version}`;
    modalDesc.textContent = pick(trainer, 'description');

    modalTags.innerHTML = trainer.tags.map(tag =>
      `<span class="badge-engine">${escapeHtml(tagLabel(tag))}</span>`
    ).join('');

    modalHotkeysTbody.innerHTML = trainer.hotkeys.map(h => `
      <tr>
        <td><span class="hotkey-badge">${escapeHtml(pick(h, 'key'))}</span></td>
        <td>${escapeHtml(pick(h, 'effect'))}</td>
      </tr>
    `).join('');

    renderInfo(trainer);
    renderInstall(trainer);

    modalDownloadBtn.href = trainer.downloadUrl;
    modalGithubBtn.href = `https://github.com/drak905/Drake-Trainer/tree/main/${trainer.repoFolder}`;

    detailModal.classList.remove('hidden');
    document.body.style.overflow = 'hidden';
  }

  function closeModal() {
    detailModal.classList.add('hidden');
    webSearchModal.classList.add('hidden');
    document.body.style.overflow = '';
  }

  function updateWebModalActions() {
    const q = webSearchInput.value.trim() || 'Game';
    modalBtnGoogle.textContent = t('web_google')(q);
    modalBtnSteam.textContent = t('web_steam')(q);
    modalBtnPcgw.textContent = t('web_pcgw')(q);
    modalBtnReq.textContent = t('web_req')(q);

    modalBtnGoogle.onclick = () => window.open(`https://www.google.com/search?q=${encodeURIComponent(q + ' trainer')}`, '_blank');
    modalBtnSteam.onclick = () => window.open(`https://store.steampowered.com/search/?term=${encodeURIComponent(q)}`, '_blank');
    modalBtnPcgw.onclick = () => window.open(`https://www.pcgamingwiki.com/w/index.php?search=${encodeURIComponent(q)}`, '_blank');
    modalBtnReq.onclick = () => window.open(issueUrl(q), '_blank');
  }

  // Events
  function attachEvents() {
    // Search input
    searchInput.addEventListener('input', (e) => {
      currentQuery = e.target.value;
      if (currentQuery) {
        clearSearchBtn.classList.add('visible');
      } else {
        clearSearchBtn.classList.remove('visible');
      }
      filterAndRender();
    });

    clearSearchBtn.addEventListener('click', () => {
      searchInput.value = '';
      currentQuery = '';
      clearSearchBtn.classList.remove('visible');
      filterAndRender();
      searchInput.focus();
    });

    // Filter chips
    filterChips.forEach(chip => {
      chip.addEventListener('click', () => {
        filterChips.forEach(c => c.classList.remove('active'));
        chip.classList.add('active');
        currentFilter = chip.dataset.filter;
        filterAndRender();
      });
    });

    // Modal close
    modalClose.addEventListener('click', closeModal);
    webModalClose.addEventListener('click', closeModal);
    detailModal.addEventListener('click', (e) => {
      if (e.target === detailModal) closeModal();
    });
    webSearchModal.addEventListener('click', (e) => {
      if (e.target === webSearchModal) closeModal();
    });

    document.addEventListener('keydown', (e) => {
      if (e.key === 'Escape') closeModal();
    });

    // Web Search Modal trigger
    btnWebSearchModal.addEventListener('click', () => {
      webSearchModal.classList.remove('hidden');
      webSearchInput.value = currentQuery || '';
      document.body.style.overflow = 'hidden';
      webSearchInput.focus();
      updateWebModalActions();
    });

    webSearchInput.addEventListener('input', updateWebModalActions);
  }

  function escapeHtml(str) {
    if (!str) return '';
    return str.replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;').replace(/"/g, '&quot;');
  }

  // Offline / Local File protocol fallback data.
  // Generated from data/trainers.json by tools/sync-site-fallback.py. Do not edit by hand.
  function getFallbackData() {
    return /* FALLBACK-DATA-START */[
      {
        "id": "afterimage",
        "title": "Afterimage",
        "thumbnail": "assets/thumbnails/afterimage.jpg",
        "version": "v1.4.0",
        "engine": "Unreal Engine 4",
        "injection": "UE4SS Lua Mod (dwmapi.dll)",
        "tags": [
          "Metroidvania",
          "Action",
          "Unreal Engine",
          "UE4SS",
          "Has Translation"
        ],
        "hasTranslation": true,
        "translationName": "Vietnamese v3.1.0",
        "downloadUrl": "https://github.com/drak905/Drake-Trainer/releases/download/v1.0.0/Afterimage-Trainer-v1.4.0.zip",
        "repoFolder": "trainers/01.Afterimage",
        "description": "High-tier Unreal Engine 4 trainer with custom draggable HUD panel, item injection, and interactive minimap scanner.",
        "description_vi": "Trainer Unreal Engine 4 cao cấp với bảng HUD kéo thả được, chèn vật phẩm và bộ quét bản đồ thu nhỏ tương tác.",
        "features": [
          "God Mode (F1)",
          "Add +100 to every bag item (F2)",
          "Add +100,000 money (F10)",
          "Unlimited Jump (F3)",
          "Game Speed x2 (F4)",
          "Infinite Dash (End)",
          "Infinite Mana (F5)",
          "One-Hit Kill (F6)",
          "Full Heal (F7)",
          "Map Item Markers (PageUp)",
          "Reveal Full Map (Del)",
          "Add +5 Talent Points (PageDown)",
          "Minimap Camera (F12)"
        ],
        "features_vi": [
          "Bất tử (F1)",
          "Cộng +100 cho mọi vật phẩm trong túi (F2)",
          "Cộng +100.000 tiền (F10)",
          "Nhảy không giới hạn (F3)",
          "Tốc độ x2 (F4)",
          "Lướt không giới hạn (End)",
          "Mana vô hạn (F5)",
          "Hạ gục một đòn (F6)",
          "Hồi đầy máu (F7)",
          "Đánh dấu vật phẩm trên bản đồ (PageUp)",
          "Hiện toàn bộ bản đồ (Del)",
          "Cộng +5 điểm thiên phú (PageDown)",
          "Camera bản đồ nhỏ (F12)"
        ],
        "hotkeys": [
          {
            "key": "F8",
            "effect": "Collapse / expand the trainer panel",
            "effect_vi": "Thu gọn / mở rộng bảng trainer"
          },
          {
            "key": "F1",
            "effect": "God Mode: The game's own Invincible flag stays on and HP is held at max. A hit, trap or fall that would take HP below 1 is rewritten to full HP.",
            "effect_vi": "Bất tử: Cờ Invincible của game luôn bật và máu giữ ở mức tối đa. Đòn đánh, bẫy hoặc cú ngã làm máu xuống dưới 1 sẽ được ghi lại thành đầy máu."
          },
          {
            "key": "F2",
            "effect": "Add +100 to every bag item: Adds 100 to every consumable and material you have or have had in the bag (a stack stops at 999). Saved with your game.",
            "effect_vi": "Cộng +100 cho mọi vật phẩm trong túi: Cộng 100 cho mọi vật phẩm tiêu hao và nguyên liệu bạn đang có hoặc từng có trong túi (mỗi chồng tối đa 999). Được lưu vào bản lưu."
          },
          {
            "key": "F10",
            "effect": "Add +100,000 money: Adds to your real wallet. Saved with your game.",
            "effect_vi": "Cộng +100.000 tiền: Cộng vào ví thật của bạn. Được lưu vào bản lưu."
          },
          {
            "key": "F3",
            "effect": "Unlimited Jump: Press jump again in mid-air to jump again (Space, a rebound key or gamepad A).",
            "effect_vi": "Nhảy không giới hạn: Bấm nhảy lần nữa khi đang ở trên không để nhảy tiếp (Space, phím đã gán lại hoặc nút A tay cầm)."
          },
          {
            "key": "F4",
            "effect": "Game Speed x2: Raises walk and run speed through the game's buff system. F9 cycles x2, x3, x4, x1.5.",
            "effect_vi": "Tốc độ x2: Tăng tốc đi và chạy qua hệ thống buff của game. F9 đổi giữa x2, x3, x4, x1,5."
          },
          {
            "key": "F9",
            "effect": "Cycle the speed multiplier: x2.0, x3.0, x4.0, x1.5 (editable in config.lua).",
            "effect_vi": "Đổi hệ số tốc độ: x2,0, x3,0, x4,0, x1,5 (sửa được trong config.lua)."
          },
          {
            "key": "End",
            "effect": "Infinite Dash: Refills the air dash constantly.",
            "effect_vi": "Lướt không giới hạn: Luôn nạp đầy lượt lướt trên không."
          },
          {
            "key": "F5",
            "effect": "Infinite Mana: Mana is refilled constantly.",
            "effect_vi": "Mana vô hạn: Mana luôn được nạp đầy."
          },
          {
            "key": "F6",
            "effect": "One-Hit Kill: Enemies are held at 1 HP, bosses too. Off by default.",
            "effect_vi": "Hạ gục một đòn: Kẻ địch bị giữ ở 1 máu, kể cả trùm. Mặc định tắt."
          },
          {
            "key": "F7",
            "effect": "Full Heal: Refills HP and mana once.",
            "effect_vi": "Hồi đầy máu: Hồi đầy máu và mana một lần."
          },
          {
            "key": "PageUp",
            "effect": "Map Item Markers: Open the map (M) to see an icon on every chest, item and money crystal you have not collected yet.",
            "effect_vi": "Đánh dấu vật phẩm trên bản đồ: Mở bản đồ (M) để thấy biểu tượng ở mọi rương, vật phẩm và tinh thể tiền bạn chưa nhặt."
          },
          {
            "key": "Del",
            "effect": "Reveal Full Map: Removes the fog of war on the map screen. Display only: exploration % and save data are untouched.",
            "effect_vi": "Hiện toàn bộ bản đồ: Xóa sương mù trên màn hình bản đồ. Chỉ đổi hiển thị: % khám phá và bản lưu không đổi."
          },
          {
            "key": "PageDown",
            "effect": "Add +5 Talent Points: Spend them in Esc > Talent. Saved with your game.",
            "effect_vi": "Cộng +5 điểm thiên phú: Tiêu trong Esc > Talent. Được lưu vào bản lưu."
          },
          {
            "key": "F12",
            "effect": "Minimap Camera: Cycles FOLLOW, REGION, OFF. A minimap in the bottom-right corner.",
            "effect_vi": "Camera bản đồ nhỏ: Đổi vòng FOLLOW, REGION, OFF. Bản đồ nhỏ ở góc dưới bên phải."
          },
          {
            "key": "Ins",
            "effect": "Mouse mode: Shows the cursor so panel rows can be clicked and the title bar dragged.",
            "effect_vi": "Chế độ chuột: Hiện con trỏ để bấm các dòng của bảng và kéo thanh tiêu đề."
          }
        ],
        "store": "Steam",
        "steamUrl": "https://store.steampowered.com/app/1701520",
        "gameBuild": "Steam build 14404437, Unreal Engine 4.26, Windows x64",
        "gameBuild_vi": "Bản Steam build 14404437, Unreal Engine 4.26, Windows x64",
        "tested": "README: tested on Steam build 14404437. Test log (v1.0): self-test 7/7 passed, and live checks of god mode against real enemies, jump, one-hit kill and money in the Items menu. Later 1.x keys (End, Del, PageDown, F12) are described in the README; no separate test record in test log.",
        "tested_vi": "README: đã thử trên bản Steam build 14404437. Nhật ký thử (v1.0): tự kiểm thử 7/7 đạt, cùng kiểm tra trực tiếp bất tử với kẻ địch thật, nhảy, hạ gục một đòn và tiền trong menu Items. Các phím 1.x sau này (End, Del, PageDown, F12) có mô tả trong README; nhật ký thử không có ghi chép kiểm thử riêng.",
        "warnings": [
          "Offline, single-player only.",
          "Wait about 30 seconds after the game starts: the panel appears then.",
          "Money, bag items and talent points you add are saved with your game.",
          "Antivirus may flag dwmapi.dll (the standard UE4SS loader). It is a false positive.",
          "F12 is used by the minimap: move the Steam screenshot key off F12."
        ],
        "warnings_vi": [
          "Chỉ dùng offline, chơi một mình.",
          "Chờ khoảng 30 giây sau khi game chạy: bảng trainer mới hiện.",
          "Tiền, vật phẩm trong túi và điểm thiên phú bạn cộng sẽ được lưu vào bản lưu.",
          "Phần mềm diệt virus có thể báo dwmapi.dll (bộ nạp UE4SS chuẩn). Đây là báo nhầm.",
          "F12 dùng cho bản đồ nhỏ: hãy đổi phím chụp màn hình Steam khỏi F12."
        ],
        "pack": {
          "version": "v3.1.0",
          "url": "https://github.com/drak905/Drake-Trainer/releases/download/v1.0.0/Afterimage-Vietnamese-v3.1.zip",
          "summary": "UE4SS Lua mod that translates the game text live in memory (about 10,400 entries) and draws it with one thin Vietnamese serif font. No game file is modified. Keep Options > Game > Language on English: the pack translates from English and adds no entry to the language menu. Checked in game: title menu, profile select, options, pause menu (items, equipment, talents, quests, achievements). Not checked: story dialogue boxes. Quest log coverage is partial. Steam build.",
          "summary_vi": "Mod Lua UE4SS dịch chữ của game trực tiếp trong bộ nhớ (khoảng 10.400 mục) và vẽ bằng một font serif mảnh có dấu tiếng Việt. Không sửa file game nào. Hãy để Options > Game > Language là English: gói dịch từ tiếng Anh và không thêm mục nào vào menu ngôn ngữ. Đã xem trong game: menu chính, chọn hồ sơ, tùy chọn, menu tạm dừng (vật phẩm, trang bị, thiên phú, nhiệm vụ, thành tựu). Chưa xem: hộp thoại cốt truyện. Nhật ký nhiệm vụ mới dịch một phần. Bản Steam."
        }
      },
      {
        "id": "astral-ascent",
        "title": "Astral Ascent",
        "thumbnail": "assets/thumbnails/astral-ascent.jpg",
        "version": "v1.0.0",
        "engine": "Chowdren (C++)",
        "injection": "Native Proxy DLL (winmm.dll)",
        "tags": [
          "Roguelite",
          "Action",
          "Chowdren",
          "Native C++",
          "Has Translation"
        ],
        "hasTranslation": true,
        "downloadUrl": "https://github.com/drak905/Drake-Trainer/raw/main/packages/AstralAscent-Trainer-v1.zip",
        "repoFolder": "trainers/02.Astral-Ascent",
        "description": "Native proxy DLL injection unlocking the hidden internal developer debug/cheat menu and memory aura hooks. Supports game version 2.7.6 (and 2.7.1); the installer finds the game on any drive, including F:\\EpicGames.",
        "description_vi": "Chèn DLL proxy gốc để mở menu debug/cheat ẩn của nhà phát triển và các hook vùng nhớ. Hỗ trợ game phiên bản 2.7.6 (vẫn chạy với 2.7.1); trình cài đặt tự tìm game trên mọi ổ đĩa, kể cả F:\\EpicGames.",
        "features": [
          "God Mode (F10)",
          "Infinite Mana (F10)",
          "Unlimited Jump (F10)",
          "One-Hit Kill (F10)",
          "Currencies (F10)",
          "Max HP setter and Heal full (F10)",
          "Editor for 123 numeric game variables (F10)"
        ],
        "features_vi": [
          "Bất tử (F10)",
          "Mana vô hạn (F10)",
          "Nhảy không giới hạn (F10)",
          "Hạ gục một đòn (F10)",
          "Tiền tệ (F10)",
          "Đặt máu tối đa và hồi đầy máu (F10)",
          "Trình sửa 123 biến số của game (F10)"
        ],
        "hotkeys": [
          {
            "key": "F10",
            "effect": "Show / hide the trainer panel: Use the game in windowed or borderless mode. Every row below is a button in this panel.",
            "effect_vi": "Ẩn / hiện bảng trainer: Dùng game ở chế độ cửa sổ hoặc cửa sổ không viền. Mọi dòng bên dưới là nút trong bảng này."
          },
          {
            "key": "Panel: God Mode",
            "effect": "God Mode: HP is locked at max. A single hit larger than max HP or an instant-death hazard can still kill.",
            "effect_vi": "Bất tử: Máu bị khóa ở mức tối đa. Một đòn lớn hơn máu tối đa hoặc bẫy chết tức thì vẫn có thể giết bạn.",
            "key_vi": "Bảng: Bất tử"
          },
          {
            "key": "Panel: Infinite Mana",
            "effect": "Infinite Mana",
            "effect_vi": "Mana vô hạn",
            "key_vi": "Bảng: Mana vô hạn"
          },
          {
            "key": "Panel: Unlimited Jump",
            "effect": "Unlimited Jump: Unlimited air jumps.",
            "effect_vi": "Nhảy không giới hạn: Nhảy trên không không giới hạn.",
            "key_vi": "Bảng: Nhảy không giới hạn"
          },
          {
            "key": "Panel: One-Hit Kill",
            "effect": "One-Hit Kill: Damage about x1000. Not verified against bosses.",
            "effect_vi": "Hạ gục một đòn: Sát thương khoảng x1000. Chưa kiểm chứng với trùm.",
            "key_vi": "Bảng: Hạ gục một đòn"
          },
          {
            "key": "Panel: Currencies",
            "effect": "Currencies: +1000 to all, set all to 99999, or infinite currency (pins the 6 currencies). Written into your save.",
            "effect_vi": "Tiền tệ: +1000 cho tất cả, đặt tất cả thành 99999, hoặc tiền vô hạn (ghim 6 loại tiền). Được ghi vào bản lưu.",
            "key_vi": "Bảng: Tiền tệ"
          },
          {
            "key": "Panel: Max HP / Heal",
            "effect": "Max HP setter and Heal full",
            "effect_vi": "Đặt máu tối đa và hồi đầy máu",
            "key_vi": "Bảng: Máu tối đa / Hồi máu"
          },
          {
            "key": "Panel: Variables",
            "effect": "Editor for 123 numeric game variables: Filter, set and lock values.",
            "effect_vi": "Trình sửa 123 biến số của game: Lọc, đặt và khóa giá trị.",
            "key_vi": "Bảng: Biến game"
          }
        ],
        "translationName": "Vietnamese v1.0.0",
        "store": "Epic Games",
        "steamUrl": "https://store.steampowered.com/app/1280930",
        "gameBuild": "Game 2.7.1 (full live test) and 2.7.6 (Epic update), Windows x64",
        "gameBuild_vi": "Game 2.7.1 (đã thử trực tiếp đầy đủ) và 2.7.6 (bản cập nhật Epic), Windows x64",
        "tested": "README: 2.7.1 fully tested live. On 2.7.6 the start-up check, the 5/5 hook patch and the HP / mana / currency self-test passed. Unlimited jump and one-hit kill were not yet seen on a real jump or hit in 2.7.6 (Test log: unlimited jump seen live earlier). One-hit kill against bosses is not verified.",
        "tested_vi": "README: bản 2.7.1 đã thử trực tiếp đầy đủ. Trên 2.7.6, kiểm tra khởi động, vá 5/5 hook và tự kiểm thử máu / mana / tiền đều đạt. Nhảy không giới hạn và hạ gục một đòn chưa được thấy trên cú nhảy hay đòn đánh thật ở 2.7.6 (Nhật ký thử: nhảy không giới hạn đã thấy trực tiếp trước đó). Hạ gục một đòn với trùm chưa kiểm chứng.",
        "warnings": [
          "Start the game from the Epic Games launcher: starting the exe directly makes it exit at once.",
          "A newer game update moves the addresses: the log then says \"unknown exe build\" and the trainer stays off.",
          "Pinned currency and any value you set are written into your save: back up \"%USERPROFILE%\\Saved Games\\Astral Ascent\" first.",
          "After a local save change Epic may show a cloud-sync conflict dialog; that choice is yours.",
          "Epic \"Verify\" does not remove it by itself but may flag the extra winmm.dll."
        ],
        "warnings_vi": [
          "Hãy mở game từ Epic Games launcher: chạy thẳng file exe thì game thoát ngay.",
          "Bản cập nhật game mới hơn làm đổi địa chỉ: nhật ký sẽ báo \"unknown exe build\" và trainer sẽ tắt.",
          "Tiền bị ghim và mọi giá trị bạn đặt đều ghi vào bản lưu: hãy sao lưu \"%USERPROFILE%\\Saved Games\\Astral Ascent\" trước.",
          "Sau khi bản lưu cục bộ thay đổi, Epic có thể hiện hộp thoại xung đột đồng bộ đám mây; lựa chọn là của bạn.",
          "Epic \"Verify\" không tự gỡ nó nhưng có thể báo tệp winmm.dll thừa."
        ],
        "pack": {
          "version": "v1.0.0",
          "url": "https://github.com/drak905/Drake-Trainer/raw/main/packages/AstralAscent-Vietnamese-v1.zip",
          "summary": "Replaces the game's English text file with a Vietnamese translation of all 13,808 entries: dialogue, spells, perks, menus and tutorials (the original is kept as .VANILLA). The game's language list is inside the exe, so the English slot now shows Vietnamese: in Options > Gameplay > Text Language choose English. Voices, text in pictures and names stay in English. Made for game 2.7.6 (Epic). Not tested in a live game session (Epic did not know the new install folder). Fully reversible; Epic \"Verify\" restores English, so run Install.bat again.",
          "summary_vi": "Thay file chữ tiếng Anh của game bằng bản dịch tiếng Việt cho toàn bộ 13.808 mục: hội thoại, phép thuật, đặc quyền, menu và hướng dẫn (file gốc được giữ thành .VANILLA). Danh sách ngôn ngữ nằm trong file exe nên ô English giờ hiện tiếng Việt: trong Options > Gameplay > Text Language hãy chọn English. Giọng nói, chữ trong hình ảnh và tên riêng vẫn là tiếng Anh. Làm cho game 2.7.6 (Epic). Chưa thử trong một phiên game thật (Epic chưa biết thư mục cài mới). Gỡ hoàn toàn được; Epic \"Verify\" sẽ trả lại tiếng Anh, khi đó hãy chạy lại Install.bat."
        }
      },
      {
        "id": "bo-path-of-the-teal-lotus",
        "title": "Bō: Path of the Teal Lotus",
        "thumbnail": "assets/thumbnails/bo-path-of-the-teal-lotus.jpg",
        "version": "v1.1.0",
        "engine": "Unity Mono",
        "injection": "BepInEx 5 + Harmony (winhttp.dll)",
        "tags": [
          "Metroidvania",
          "Platformer",
          "Unity",
          "BepInEx",
          "Has Translation"
        ],
        "hasTranslation": true,
        "translationName": "Vietnamese v1.0.0",
        "downloadUrl": "https://github.com/drak905/Drake-Trainer/releases/download/v1.0.0/Bo-Trainer-v1.zip",
        "repoFolder": "trainers/03.Bo-Path-of-the-Teal-Lotus",
        "description": "Seamless Harmony plugin offering spike-safe invulnerability, Daruma air-reset, and live collectible map overlay.",
        "description_vi": "Plugin Harmony mượt mà giúp miễn nhiễm gai nhọn, hồi Daruma khi ở trên không và hiện lớp phủ bản đồ vật phẩm thu thập theo thời gian thực.",
        "features": [
          "God Mode (F1)",
          "Collectibles on map (F2)",
          "Add Money (F3)",
          "Infinite Money (F4)",
          "Unlimited Jump (F5)",
          "Speed x2 (F6)",
          "One-Hit Kill (F7)",
          "Infinite Tea (F8)",
          "Full Heal (F9)",
          "Infinite Items (F10)",
          "Add Items (F11)",
          "Return to safe ground (Home)"
        ],
        "features_vi": [
          "Bất tử (F1)",
          "Vật phẩm thu thập trên bản đồ (F2)",
          "Cộng tiền (F3)",
          "Tiền vô hạn (F4)",
          "Nhảy không giới hạn (F5)",
          "Tốc độ x2 (F6)",
          "Hạ gục một đòn (F7)",
          "Trà vô hạn (F8)",
          "Hồi đầy máu (F9)",
          "Vật phẩm vô hạn (F10)",
          "Cộng vật phẩm (F11)",
          "Về chỗ đứng an toàn (Home)"
        ],
        "hotkeys": [
          {
            "key": "F1",
            "effect": "God Mode: No damage from enemies or projectiles, and traps are harmless.",
            "effect_vi": "Bất tử: Không nhận sát thương từ kẻ địch hay đạn, bẫy vô hại."
          },
          {
            "key": "F2",
            "effect": "Collectibles on map: Toggles every collectible and quest item (and the Kodama) on the map.",
            "effect_vi": "Vật phẩm thu thập trên bản đồ: Bật / tắt mọi vật phẩm thu thập và nhiệm vụ (kể cả Kodama) trên bản đồ."
          },
          {
            "key": "F3",
            "effect": "Add Money: Adds +10,000 fox flames (Kitsunebi) per press.",
            "effect_vi": "Cộng tiền: Cộng +10.000 hỏa hồ (Kitsunebi) mỗi lần bấm."
          },
          {
            "key": "F4",
            "effect": "Infinite Money: Keeps fox flames at 99,999 whenever you spend them.",
            "effect_vi": "Tiền vô hạn: Giữ hỏa hồ ở mức 99.999 mỗi khi bạn tiêu."
          },
          {
            "key": "F5",
            "effect": "Unlimited Jump: Unlimited mid-air jumps.",
            "effect_vi": "Nhảy không giới hạn: Nhảy trên không không giới hạn."
          },
          {
            "key": "F6",
            "effect": "Speed x2: Doubles run speed and glide speed.",
            "effect_vi": "Tốc độ x2: Nhân đôi tốc độ chạy và lướt."
          },
          {
            "key": "F7",
            "effect": "One-Hit Kill: Every staff, Daruma or bat hit deals 9,999 damage to enemies and bosses. It can skip boss phase animations.",
            "effect_vi": "Hạ gục một đòn: Mọi đòn gậy, Daruma hoặc dơi gây 9.999 sát thương cho kẻ địch và trùm. Có thể bỏ qua hoạt ảnh chuyển pha của trùm."
          },
          {
            "key": "F8",
            "effect": "Infinite Tea: Healing and Daruma cost no tea.",
            "effect_vi": "Trà vô hạn: Hồi máu và Daruma không tốn trà."
          },
          {
            "key": "F9",
            "effect": "Full Heal: Restores health and tea once.",
            "effect_vi": "Hồi đầy máu: Hồi đầy máu và trà một lần."
          },
          {
            "key": "F10",
            "effect": "Infinite Items: Keeps the 8 crafting / shop resources topped up.",
            "effect_vi": "Vật phẩm vô hạn: Giữ 8 nguyên liệu chế tạo / cửa hàng luôn đầy."
          },
          {
            "key": "F11",
            "effect": "Add Items: Adds +99 of each of those resources per press (max 999).",
            "effect_vi": "Cộng vật phẩm: Cộng +99 mỗi loại nguyên liệu đó cho mỗi lần bấm (tối đa 999)."
          },
          {
            "key": "F12",
            "effect": "Overlay: Show / hide the on-screen key list.",
            "effect_vi": "Lớp hiển thị: Ẩn / hiện danh sách phím trên màn hình."
          },
          {
            "key": "Home",
            "effect": "Return to safe ground: Puts you back on the last solid ground you stood on.",
            "effect_vi": "Về chỗ đứng an toàn: Đưa bạn về chỗ đất vững cuối cùng bạn đã đứng."
          }
        ],
        "store": "GOG",
        "steamUrl": "https://store.steampowered.com/app/1614440",
        "gameBuild": "GOG build 59597633621004325 (Unity Mono, Windows x64)",
        "gameBuild_vi": "Bản GOG build 59597633621004325 (Unity Mono, Windows x64)",
        "tested": "Test log (v1.0): self-test 9/9 passed; live checks of hotkeys, money display, speed and jump height. Not tested live against a real enemy hit (god mode and one-hit kill are covered by the hook self-test). Only the GOG build was tested; other builds of the same Unity-Mono version should work because hooks are by method name.",
        "tested_vi": "Nhật ký thử (v1.0): tự kiểm thử 9/9 đạt; kiểm tra trực tiếp phím tắt, hiển thị tiền, tốc độ và độ cao nhảy. Chưa thử trực tiếp với đòn đánh của kẻ địch thật (bất tử và hạ gục một đòn được kiểm bằng tự kiểm thử hook). Mới thử trên bản GOG; các bản khác cùng phiên bản Unity-Mono nên chạy được vì hook theo tên phương thức.",
        "warnings": [
          "Offline, single-player only.",
          "If the game saves while Infinite Money / Add Money is on, the save keeps those numbers: back up %USERPROFILE%\\AppData\\LocalLow\\Squid Shock Studios\\Bo\\ first.",
          "One-Hit Kill can skip boss phase animations.",
          "Antivirus can quarantine winhttp.dll: allow-list the game folder."
        ],
        "warnings_vi": [
          "Chỉ dùng offline, chơi một mình.",
          "Nếu game lưu khi Tiền vô hạn / Cộng tiền đang bật, bản lưu sẽ giữ các con số đó: hãy sao lưu %USERPROFILE%\\AppData\\LocalLow\\Squid Shock Studios\\Bo\\ trước.",
          "Hạ gục một đòn có thể bỏ qua hoạt ảnh chuyển pha của trùm.",
          "Phần mềm diệt virus có thể cách ly winhttp.dll: hãy thêm thư mục game vào danh sách cho phép."
        ],
        "pack": {
          "version": "v1.0.0",
          "url": "https://github.com/drak905/Drake-Trainer/releases/download/v1.0.0/Bo-Vietnamese-v1.zip",
          "summary": "BepInEx 5 plugin that adds Vietnamese to the game's own language menu: about 3,100 UI, item, quest and lore texts and all 1,857 spoken dialogue lines, drawn with Noto Sans (OFL) fonts built at run time. Choose Options > Gameplay > Language > Tiếng Việt. No game file is modified; shares BepInEx with the trainer. Built and tested on the GOG build 59597633621004325: self-test 17/17 passed and the main screens were seen in game. Not checked line by line: every dialogue line and every boss / DLC text.",
          "summary_vi": "Plugin BepInEx 5 thêm tiếng Việt vào menu ngôn ngữ của chính game: khoảng 3.100 chuỗi giao diện, vật phẩm, nhiệm vụ và truyện cùng đủ 1.857 câu thoại, vẽ bằng font Noto Sans (OFL) dựng lúc chạy. Chọn Options > Gameplay > Language > Tiếng Việt. Không sửa file game nào; dùng chung BepInEx với trainer. Làm và thử trên bản GOG 59597633621004325: tự kiểm thử 17/17 đạt và đã xem các màn hình chính trong game. Chưa kiểm từng dòng: mọi câu thoại và chữ của trùm / DLC."
        }
      },
      {
        "id": "creature-in-the-well",
        "title": "Creature in the Well",
        "thumbnail": "assets/thumbnails/creature-in-the-well.jpg",
        "version": "v1.0.0",
        "engine": "Unreal Engine 4 (x64)",
        "injection": "Native Proxy DLL (xinput1_3.dll)",
        "tags": [
          "Action",
          "Pinball-Hack-and-Slash",
          "Unreal Engine",
          "Native C++"
        ],
        "hasTranslation": false,
        "downloadUrl": "https://github.com/drak905/Drake-Trainer/releases/download/v1.0.0/CITW-Trainer-v1.zip",
        "repoFolder": "trainers/04.Creature-in-the-Well",
        "description": "Direct XInput proxy DLL providing energy locking, instant weapon charging, and core overload mechanics.",
        "description_vi": "DLL proxy XInput trực tiếp, khóa năng lượng, nạp vũ khí tức thì và cơ chế quá tải lõi.",
        "features": [
          "God Mode (F1)",
          "Infinite Money (F2)",
          "Add Money (F3)",
          "Unlimited Dash (F4)",
          "Speed x2 (F5)",
          "One-Hit Kill (F6)",
          "Full Heal (F7)"
        ],
        "features_vi": [
          "Bất tử (F1)",
          "Tiền vô hạn (F2)",
          "Cộng tiền (F3)",
          "Lướt không giới hạn (F4)",
          "Tốc độ x2 (F5)",
          "Hạ gục một đòn (F6)",
          "Hồi đầy máu (F7)"
        ],
        "hotkeys": [
          {
            "key": "F1",
            "effect": "God Mode: Health can never go down.",
            "effect_vi": "Bất tử: Máu không bao giờ giảm."
          },
          {
            "key": "F2",
            "effect": "Infinite Money: Temple Power (the currency) is never spent.",
            "effect_vi": "Tiền vô hạn: Temple Power (tiền của game) không bao giờ bị tiêu."
          },
          {
            "key": "F3",
            "effect": "Add Money: +1000 Temple Power per press. Needs a loaded save slot.",
            "effect_vi": "Cộng tiền: +1000 Temple Power mỗi lần bấm. Cần đã nạp một bản lưu."
          },
          {
            "key": "F4",
            "effect": "Unlimited Dash: No dash cooldown and dashes can be chained. The game has no jump button, so this is its \"jump\". Not tried with a real dash input.",
            "effect_vi": "Lướt không giới hạn: Không hồi chiêu lướt và có thể lướt liên tục. Game không có nút nhảy nên đây là \"nhảy\" của game. Chưa thử với thao tác lướt thật."
          },
          {
            "key": "F5",
            "effect": "Speed x2: Move speed and acceleration x2.",
            "effect_vi": "Tốc độ x2: Tốc độ di chuyển và gia tốc x2."
          },
          {
            "key": "F6",
            "effect": "One-Hit Kill: Hero attack power 99999. Only the attack value was checked, not enemies dying in a fight.",
            "effect_vi": "Hạ gục một đòn: Sức tấn công của nhân vật 99999. Mới kiểm tra giá trị tấn công, chưa kiểm tra kẻ địch chết trong trận."
          },
          {
            "key": "F7",
            "effect": "Full Heal: Health back to 100. Needs a loaded save slot.",
            "effect_vi": "Hồi đầy máu: Máu về 100. Cần đã nạp một bản lưu."
          },
          {
            "key": "F9",
            "effect": "Cycle speed: x2 / x3 / x4 / x1.5.",
            "effect_vi": "Đổi hệ số tốc độ: x2 / x3 / x4 / x1,5."
          },
          {
            "key": "F12",
            "effect": "Overlay: Show or hide the overlay.",
            "effect_vi": "Lớp hiển thị: Ẩn hoặc hiện lớp hiển thị."
          }
        ],
        "store": "Epic Games",
        "steamUrl": "https://store.steampowered.com/app/852300",
        "gameBuild": "Epic build 1.0.0-137001-1 (Unreal Engine 4, x64)",
        "gameBuild_vi": "Bản Epic build 1.0.0-137001-1 (Unreal Engine 4, x64)",
        "tested": "Test log: self-test 7/7 passed (save backed up and restored). README known limits: unlimited dash was not tried with a real dash input; one-hit kill only checked the hero attack value, not enemies dying in a fight.",
        "tested_vi": "Nhật ký thử: tự kiểm thử 7/7 đạt (đã sao lưu và khôi phục bản lưu). Giới hạn trong README: lướt không giới hạn chưa thử với thao tác lướt thật; hạ gục một đòn mới kiểm tra giá trị tấn công, chưa kiểm tra kẻ địch chết trong trận.",
        "warnings": [
          "Offline, single-player only. Other game builds: the installer warns and the trainer skips any hook it cannot find.",
          "Add money and Full heal need a loaded save slot."
        ],
        "warnings_vi": [
          "Chỉ dùng offline, chơi một mình. Bản game khác: trình cài sẽ cảnh báo và trainer bỏ qua hook nào không tìm được.",
          "Cộng tiền và Hồi đầy máu cần đã nạp một bản lưu."
        ]
      },
      {
        "id": "dead-cells",
        "title": "Dead Cells",
        "thumbnail": "assets/thumbnails/dead-cells.jpg",
        "version": "v1.0.0",
        "engine": "HashLink / Heaps",
        "injection": "HashLink Bytecode Patcher",
        "tags": [
          "Roguelite",
          "Metroidvania",
          "HashLink",
          "Bytecode Patch",
          "Has Translation"
        ],
        "hasTranslation": true,
        "translationName": "Vietnamese v1.0.0",
        "downloadUrl": "https://github.com/drak905/Drake-Trainer/releases/download/v1.0.0/DeadCells-Trainer-v1.zip",
        "repoFolder": "trainers/05.Dead-Cells",
        "description": "Direct bytecode patcher for the HashLink VM bytecode structure, guaranteeing clean cell & gold locking.",
        "description_vi": "Trình vá bytecode trực tiếp cho cấu trúc bytecode của máy ảo HashLink, đảm bảo khóa Cells và vàng ổn định.",
        "features": [
          "God Mode (F1)",
          "Add money (F2)",
          "Unlimited gold & cells (F3)",
          "Unlimited Jumps (F4)",
          "Speed x2 (F5)",
          "Reveal map & items (F6)",
          "Unlimited items (F7)",
          "Full heal (F8)"
        ],
        "features_vi": [
          "Bất tử (F1)",
          "Cộng tiền (F2)",
          "Vàng và cell vô hạn (F3)",
          "Nhảy không giới hạn (F4)",
          "Tốc độ x2 (F5)",
          "Hiện bản đồ và vật phẩm (F6)",
          "Vật phẩm vô hạn (F7)",
          "Hồi đầy máu (F8)"
        ],
        "hotkeys": [
          {
            "key": "F1",
            "effect": "God Mode: Attacks, traps and falls do not hit you; instant-kill calls are ignored; health is refilled if anything still gets through. Toggle.",
            "effect_vi": "Bất tử: Đòn đánh, bẫy và cú ngã không trúng bạn; lệnh chết tức thì bị bỏ qua; máu được hồi nếu vẫn có gì lọt qua. Bật / tắt."
          },
          {
            "key": "F2",
            "effect": "Add money: +100,000 gold and +500 cells. One press.",
            "effect_vi": "Cộng tiền: +100.000 vàng và +500 cell. Bấm một lần."
          },
          {
            "key": "F3",
            "effect": "Unlimited gold & cells: Spending gold or cells does not lower them. Toggle.",
            "effect_vi": "Vàng và cell vô hạn: Tiêu vàng hoặc cell không làm giảm. Bật / tắt."
          },
          {
            "key": "F4",
            "effect": "Unlimited Jumps: Jump again in mid-air as many times as you like. Toggle.",
            "effect_vi": "Nhảy không giới hạn: Nhảy tiếp trên không bao nhiêu lần tùy ý. Bật / tắt."
          },
          {
            "key": "F5",
            "effect": "Speed x2: Running speed +100%. Toggle.",
            "effect_vi": "Tốc độ x2: Tốc độ chạy +100%. Bật / tắt."
          },
          {
            "key": "F6",
            "effect": "Reveal map & items: Reveals the whole level map (rooms, items, chests, scrolls, exits, elites); runs again on each new level. Toggle.",
            "effect_vi": "Hiện bản đồ và vật phẩm: Hiện toàn bộ bản đồ màn chơi (phòng, vật phẩm, rương, cuộn giấy, lối ra, tinh anh); chạy lại ở mỗi màn mới. Bật / tắt."
          },
          {
            "key": "F7",
            "effect": "Unlimited items: Health flasks never run out, ammo weapons never run dry and skills have no cooldown. Toggle.",
            "effect_vi": "Vật phẩm vô hạn: Bình máu không cạn, vũ khí đạn không hết và kỹ năng không hồi chiêu. Bật / tắt."
          },
          {
            "key": "F8",
            "effect": "Full heal: Restores all health. One press.",
            "effect_vi": "Hồi đầy máu: Hồi đầy máu. Bấm một lần."
          },
          {
            "key": "F12",
            "effect": "Trainer menu: Hides / shows the menu in the top-left corner.",
            "effect_vi": "Menu trainer: Ẩn / hiện menu ở góc trên bên trái."
          }
        ],
        "store": "Epic Games",
        "steamUrl": "https://store.steampowered.com/app/588650",
        "gameBuild": "Epic build, version 35 (1.25.2Win-8b5231cd25)",
        "gameBuild_vi": "Bản Epic, phiên bản 35 (1.25.2Win-8b5231cd25)",
        "tested": "README test status: the patched game loads and reaches the title screen through the Epic launcher; Install.bat and Uninstall.bat were tested on a copy of the game files (install, already-installed, uninstall restores the original hashes); quitting from the title screen was tested before and after the quit fix. Not yet checked in a run: the effect of each F-key during gameplay, and how the menu looks in game.",
        "tested_vi": "Tình trạng kiểm thử trong README: game đã vá chạy được và vào tới màn hình tiêu đề qua Epic launcher; Install.bat và Uninstall.bat đã thử trên bản sao tệp game (cài, đã cài, gỡ trả lại đúng mã băm gốc); thoát từ màn hình tiêu đề đã thử trước và sau bản sửa lỗi thoát. Chưa kiểm tra trong một ván chơi: tác dụng của từng phím F khi đang chơi, và menu trông thế nào trong game.",
        "warnings": [
          "Start the game from the Epic Games launcher: starting deadcells.exe directly makes it quit with \"Epic init failed\".",
          "The installer patches deadcells.exe and libhl.dll (a quit fix) and backs up your saves and the originals. A game update or Epic \"Verify\" removes the trainer: run Install.bat again.",
          "For another game version the installer rebuilds the patch and needs Python 3.8 or newer.",
          "Gold, cells and items you get while a cheat is on are saved like normal progress."
        ],
        "warnings_vi": [
          "Hãy mở game từ Epic Games launcher: chạy thẳng deadcells.exe thì game thoát với lỗi \"Epic init failed\".",
          "Trình cài vá deadcells.exe và libhl.dll (bản sửa lỗi thoát game) và sao lưu bản lưu cùng tệp gốc. Cập nhật game hoặc Epic \"Verify\" sẽ gỡ trainer: hãy chạy lại Install.bat.",
          "Với phiên bản game khác, trình cài tự dựng lại bản vá và cần Python 3.8 trở lên.",
          "Vàng, cell và vật phẩm bạn nhận khi cheat đang bật được lưu như tiến trình bình thường."
        ],
        "pack": {
          "version": "v1.0.0",
          "url": "https://github.com/drak905/Drake-Trainer/releases/download/v1.0.0/DeadCells-Vietnamese-v1.zip",
          "summary": "Adds Tiếng Việt as a new language (English and the others stay): 5,594 texts (menus, items, mutations, enemies, biomes, dialogue, lore, DLC) and Vietnamese letters added to every Latin font. On the title screen choose Options > Language > Tiếng Việt (the game only allows this on the title screen). The installer patches deadcells.exe, adds res1.pak and backs up your saves. Made on the Epic build 1.25.2Win-8b5231cd25. Install / uninstall were tested on copies of the game files; not checked by playing a full run: text fit in every panel.",
          "summary_vi": "Thêm Tiếng Việt làm ngôn ngữ mới (tiếng Anh và các ngôn ngữ khác vẫn còn): 5.594 đoạn chữ (menu, vật phẩm, đột biến, kẻ địch, khu vực, hội thoại, truyện, DLC) và chữ cái tiếng Việt được thêm vào mọi font Latin. Ở màn hình tiêu đề chọn Options > Language > Tiếng Việt (game chỉ cho đổi ở màn hình tiêu đề). Trình cài vá deadcells.exe, thêm res1.pak và sao lưu bản lưu. Làm trên bản Epic 1.25.2Win-8b5231cd25. Đã thử cài / gỡ trên bản sao tệp game; chưa kiểm bằng cách chơi trọn một ván: chữ có vừa khung ở mọi bảng hay không."
        }
      },
      {
        "id": "deaths-gambit-afterlife",
        "title": "Death's Gambit: Afterlife",
        "thumbnail": "assets/thumbnails/deaths-gambit-afterlife.jpg",
        "version": "v4.1.0",
        "engine": "GameMaker Studio 2 (VM)",
        "injection": "UTMT Hook + xdelta3 Delta Patch",
        "tags": [
          "Souls-like",
          "Metroidvania",
          "GameMaker",
          "Bytecode Delta",
          "Has Translation"
        ],
        "hasTranslation": true,
        "downloadUrl": "https://github.com/drak905/Drake-Trainer/raw/main/packages/DG-Afterlife-Trainer-v4-portable.zip",
        "repoFolder": "trainers/06.Deaths-Gambit-Afterlife",
        "description": "Compact 1MB xdelta binary patch modifying GMS2 VM bytecode for infinite jumps, feather locks, and instant essence. Trainer v4.1 also recognises the Vietnamese build, finds the game on any drive and can be combined with the Vietnamese pack.",
        "description_vi": "Bản vá nhị phân xdelta nhỏ gọn khoảng 1 MB sửa bytecode máy ảo GMS2: nhảy vô hạn, khóa lông vũ hồi máu và essence tức thì. Bản v4.1 nhận ra cả bản Việt hóa, tự tìm game trên mọi ổ đĩa và có thể dùng chung với gói Việt hóa.",
        "features": [
          "God Mode + Infinite Feathers (F1)",
          "Infinite Endurance + Soul Energy + Ammo (F2)",
          "Essence Pickup Bonus +999 (F3)",
          "Unlimited Air Jump (F4)",
          "One-Hit Kill (F5)",
          "Instant +99,999 Ultra Essence (G)"
        ],
        "features_vi": [
          "Bất tử + Lông vũ vô hạn (F1)",
          "Sức bền + năng lượng linh hồn + đạn vô hạn (F2)",
          "Thưởng nhặt essence +999 (F3)",
          "Nhảy trên không không giới hạn (F4)",
          "Hạ gục một đòn (F5)",
          "Tức thì +99.999 Ultra Essence (G)"
        ],
        "hotkeys": [
          {
            "key": "F1",
            "effect": "God Mode + Infinite Healing Feathers",
            "effect_vi": "Bất tử + Lông vũ hồi máu vô hạn"
          },
          {
            "key": "F2",
            "effect": "Infinite Endurance + Soul Energy + Ammo",
            "effect_vi": "Sức bền + năng lượng linh hồn + đạn vô hạn"
          },
          {
            "key": "F3",
            "effect": "Essence Pickup Bonus (+999 per pickup)",
            "effect_vi": "Thưởng nhặt essence (+999 mỗi lần nhặt)"
          },
          {
            "key": "F4",
            "effect": "Unlimited Air Jumps",
            "effect_vi": "Nhảy trên không không giới hạn"
          },
          {
            "key": "F5",
            "effect": "One-Hit Kill (Safe against merchants/NPCs)",
            "effect_vi": "Hạ gục một đòn (an toàn với thương nhân/NPC)"
          },
          {
            "key": "G",
            "effect": "Instant +99,999 Ultra Essence & Auto-Save",
            "effect_vi": "Tức thì +99.999 Ultra Essence và tự động lưu"
          }
        ],
        "translationName": "Vietnamese v1.0.0",
        "store": "Epic Games",
        "steamUrl": "https://store.steampowered.com/app/356650",
        "gameBuild": "Epic build; the installer checks the exact data.win hash and refuses other builds",
        "gameBuild_vi": "Bản Epic; trình cài kiểm tra đúng mã băm data.win và từ chối bản khác",
        "tested": "Test log: the portable package and the Apply / Revert scripts were tested end to end (apply, re-apply, revert), and the xdelta round trip was hash-verified. v4.1 (Vietnamese-aware installer): installers proven by file hash only, no live run (test log 2026-12-02).",
        "tested_vi": "Nhật ký thử: gói di động cùng các script Apply / Revert đã thử từ đầu đến cuối (áp dụng, áp dụng lại, hoàn tác) và xdelta đã kiểm chứng vòng đi-về bằng mã băm. v4.1 (trình cài biết bản Việt hóa): chỉ kiểm chứng bằng mã băm tệp, chưa chạy thật (nhật ký thử 02/12/2026).",
        "warnings": [
          "Needs about 1 GB free disk space while installing (488 MB backup of data.win plus a temp file).",
          "A game update overwrites data.win: run Apply-Patch.ps1 again. Epic \"Verify\" also removes the trainer.",
          "F5 (one-hit kill) is off by default because merchants and quest NPCs share the enemy data.",
          "Windows SmartScreen or antivirus may flag xdelta3.exe: it is the unmodified official binary."
        ],
        "warnings_vi": [
          "Cần khoảng 1 GB trống khi cài (bản sao lưu data.win 488 MB cộng một tệp tạm).",
          "Cập nhật game ghi đè data.win: hãy chạy lại Apply-Patch.ps1. Epic \"Verify\" cũng gỡ trainer.",
          "F5 (hạ gục một đòn) mặc định tắt vì thương nhân và NPC nhiệm vụ dùng chung dữ liệu với kẻ địch.",
          "Windows SmartScreen hoặc phần mềm diệt virus có thể báo xdelta3.exe: đây là tệp chính thức chưa sửa."
        ],
        "install": [
          "Download the ZIP and extract it anywhere.",
          "Close the game.",
          "Run Apply-Patch.ps1 (right-click > Run with PowerShell, or double-click Install.bat). If the game folder is not found, paste it when asked.",
          "Wait for \"Done. Trainer v4 installed.\" Your original file is kept as data.win.VANILLA.",
          "Start the game and use the keys above."
        ],
        "install_vi": [
          "Tải tệp ZIP và giải nén ở bất kỳ đâu.",
          "Tắt game.",
          "Chạy Apply-Patch.ps1 (nhấp chuột phải > Run with PowerShell, hoặc nhấp đúp Install.bat). Nếu không tìm thấy thư mục game, hãy dán đường dẫn khi được hỏi.",
          "Chờ dòng \"Done. Trainer v4 installed.\" Tệp gốc của bạn được giữ thành data.win.VANILLA.",
          "Mở game và dùng các phím ở trên."
        ],
        "uninstall": "Run Revert-Patch.ps1 (restores data.win.VANILLA), or Uninstall.bat. Epic \"Verify\" also works. Saves are never touched.",
        "uninstall_vi": "Chạy Revert-Patch.ps1 (khôi phục data.win.VANILLA) hoặc Uninstall.bat. Epic \"Verify\" cũng được. Bản lưu không bao giờ bị đụng tới.",
        "pack": {
          "version": "v1.0.0",
          "url": "https://github.com/drak905/Drake-Trainer/raw/main/packages/DeathsGambit-Vietnamese-v1.zip",
          "summary": "Adds Tiếng Việt to the game's own language list (Options > Language, last entry): all 5,302 texts translated, with a Noto Serif font. Voices (3,800+ audio files), text drawn inside pictures and damage numbers stay in English. The installer checks the data.win hash and picks the right step: Vietnamese alone, or Vietnamese plus the trainer (Install.bat -WithTrainer). Epic build. Installer proven by file hash; no live run is recorded. After an update or Epic \"Verify\", run Install.bat again.",
          "summary_vi": "Thêm Tiếng Việt vào danh sách ngôn ngữ của chính game (Options > Language, mục cuối): dịch đủ 5.302 đoạn chữ, kèm font Noto Serif. Giọng nói (hơn 3.800 tệp âm thanh), chữ vẽ trong hình ảnh và số sát thương vẫn là tiếng Anh. Trình cài kiểm tra mã băm data.win và chọn đúng bước: chỉ Việt hóa, hoặc Việt hóa cùng trainer (Install.bat -WithTrainer). Bản Epic. Trình cài được kiểm chứng bằng mã băm tệp; không có ghi chép chạy thật. Sau khi cập nhật hoặc Epic \"Verify\", hãy chạy lại Install.bat."
        }
      },
      {
        "id": "ghost-song",
        "title": "Ghost Song",
        "thumbnail": "assets/thumbnails/ghost-song.jpg",
        "version": "v2.0.0",
        "engine": "Unity IL2CPP (DX11)",
        "injection": "Native Proxy (version.dll) + ImGui DX11",
        "tags": [
          "Metroidvania",
          "Atmospheric",
          "Unity IL2CPP",
          "ImGui Overlay",
          "Has Translation"
        ],
        "hasTranslation": true,
        "translationName": "Vietnamese v1.0.0",
        "downloadUrl": "https://github.com/drak905/Drake-Trainer/releases/download/v1.0.0/GhostSong-Trainer-v2.zip",
        "repoFolder": "trainers/07.Ghost-Song",
        "description": "Native version.dll proxy with MinHook and DX11 Present hook rendering a full Dear ImGui in-game menu.",
        "description_vi": "DLL proxy version.dll dùng MinHook và hook Present của DX11 để vẽ menu Dear ImGui đầy đủ trong game.",
        "features": [
          "God Mode (F1)",
          "Add Spirit (F2)",
          "Infinite Spirit (F3)",
          "Unlimited Jump (F4)",
          "Move speed x2 (F5)",
          "One-Hit Kill (F6)",
          "Heal (F7)",
          "Infinite Stamina (F8)",
          "Show all on map (F9)",
          "Give all items (F11)"
        ],
        "features_vi": [
          "Bất tử (F1)",
          "Cộng Spirit (F2)",
          "Spirit vô hạn (F3)",
          "Nhảy không giới hạn (F4)",
          "Tốc độ di chuyển x2 (F5)",
          "Hạ gục một đòn (F6)",
          "Hồi máu (F7)",
          "Thể lực vô hạn (F8)",
          "Hiện tất cả trên bản đồ (F9)",
          "Nhận mọi vật phẩm (F11)"
        ],
        "hotkeys": [
          {
            "key": "F10 / Insert",
            "effect": "Show / hide the in-game menu: Dear ImGui menu drawn inside the game window; the menu can be switched to Vietnamese in its Settings.",
            "effect_vi": "Ẩn / hiện menu trong game: Menu Dear ImGui vẽ ngay trong cửa sổ game; có thể đổi menu sang tiếng Việt trong mục Cài đặt của menu."
          },
          {
            "key": "F1",
            "effect": "God Mode: Sets the game's own immortal flag and keeps health full.",
            "effect_vi": "Bất tử: Bật cờ bất tử của chính game và giữ máu đầy."
          },
          {
            "key": "F2",
            "effect": "Add Spirit: Adds an amount (default 10000) of Spirit and raises the Spirit cap by the same amount.",
            "effect_vi": "Cộng Spirit: Cộng một lượng Spirit (mặc định 10000) và nâng mức tối đa Spirit thêm đúng bấy nhiêu."
          },
          {
            "key": "F3",
            "effect": "Infinite Spirit: Cap 99999 and the balance kept full. Turning it off restores your original cap.",
            "effect_vi": "Spirit vô hạn: Mức tối đa 99999 và số dư luôn đầy. Tắt đi sẽ trả lại mức tối đa ban đầu."
          },
          {
            "key": "F4",
            "effect": "Unlimited Jump: 99 extra air jumps. Turning it off restores the original value.",
            "effect_vi": "Nhảy không giới hạn: 99 lần nhảy trên không thêm. Tắt đi sẽ trả lại giá trị ban đầu."
          },
          {
            "key": "F5",
            "effect": "Move speed x2: Doubles run speed. Turning it off puts it back.",
            "effect_vi": "Tốc độ di chuyển x2: Nhân đôi tốc độ chạy. Tắt đi sẽ trả lại như cũ."
          },
          {
            "key": "F6",
            "effect": "One-Hit Kill: Any enemy that takes damage dies. Bosses with phases may behave oddly.",
            "effect_vi": "Hạ gục một đòn: Kẻ địch nào nhận sát thương đều chết. Trùm có nhiều pha có thể hoạt động lạ."
          },
          {
            "key": "F7",
            "effect": "Heal: Health to maximum.",
            "effect_vi": "Hồi máu: Máu về mức tối đa."
          },
          {
            "key": "F8",
            "effect": "Infinite Stamina: Stamina kept at maximum.",
            "effect_vi": "Thể lực vô hạn: Thể lực luôn ở mức tối đa."
          },
          {
            "key": "F9",
            "effect": "Show all on map: Unlocks every map chunk and redraws the map.",
            "effect_vi": "Hiện tất cả trên bản đồ: Mở khóa mọi mảnh bản đồ và vẽ lại bản đồ."
          },
          {
            "key": "F11",
            "effect": "Give all items: Every item, like the game's own cheat. In the menu you must click twice (confirmation).",
            "effect_vi": "Nhận mọi vật phẩm: Mọi vật phẩm, giống mã gian lận của chính game. Trong menu phải bấm hai lần (xác nhận)."
          },
          {
            "key": "F12",
            "effect": "Write diagnostics: Writes the game state to gs_trainer.log (useful for bug reports).",
            "effect_vi": "Ghi chẩn đoán: Ghi trạng thái game vào gs_trainer.log (hữu ích khi báo lỗi)."
          }
        ],
        "store": "GOG",
        "steamUrl": "https://store.steampowered.com/app/347800",
        "gameBuild": "Retail build 1.2.12b (Unity 2020.3.36 IL2CPP, x64); tested on GOG",
        "gameBuild_vi": "Bản bán lẻ 1.2.12b (Unity 2020.3.36 IL2CPP, x64); đã thử trên bản GOG",
        "tested": "Test log (v2.0): self-test passed (PASS_READY_FOR_HUMAN, 4/4 hooks); live checks of the menu, hotkeys F10 / F1 / F2 / F3 / F5 / F6 / F9, the Vietnamese menu and coexistence with the Vietnamese pack. Not verified: the Steam build (installer path logic only), exclusive fullscreen, controller-only play with the menu open, and one-hit kill or speed on a real enemy in that session.",
        "tested_vi": "Nhật ký thử (v2.0): tự kiểm thử đạt (PASS_READY_FOR_HUMAN, 4/4 hook); kiểm tra trực tiếp menu, phím F10 / F1 / F2 / F3 / F5 / F6 / F9, menu tiếng Việt và chạy cùng bản Việt hóa. Chưa kiểm chứng: bản Steam (chỉ kiểm logic tìm đường dẫn của trình cài), chế độ toàn màn hình độc quyền, chơi chỉ bằng tay cầm khi menu đang mở, và hạ gục một đòn hay tốc độ trên kẻ địch thật trong phiên đó.",
        "warnings": [
          "Single-player only. The trainer works only inside a running game (load a save or start a new game).",
          "Add Spirit, Infinite Spirit and Give all items change your save: copy %USERPROFILE%\\AppData\\LocalLow\\Old Moon\\GhostSong\\SaveData first.",
          "Antivirus may flag version.dll as \"DLL hijacking\": it is a false positive and the full source is included. Not compatible with another mod that ships version.dll."
        ],
        "warnings_vi": [
          "Chỉ dùng khi chơi một mình. Trainer chỉ hoạt động khi game đang chạy (nạp bản lưu hoặc bắt đầu game mới).",
          "Cộng Spirit, Spirit vô hạn và Nhận mọi vật phẩm làm đổi bản lưu: hãy sao chép %USERPROFILE%\\AppData\\LocalLow\\Old Moon\\GhostSong\\SaveData trước.",
          "Phần mềm diệt virus có thể báo version.dll là \"DLL hijacking\": đây là báo nhầm và có kèm mã nguồn đầy đủ. Không tương thích với mod khác cũng dùng version.dll."
        ],
        "pack": {
          "version": "v1.0.0",
          "url": "https://github.com/drak905/Drake-Trainer/releases/download/v1.0.0/GhostSong-Vietnamese-v1.zip",
          "summary": "Winmm.dll proxy that adds Vietnamese to the game's language selector (569 UI texts and 5,261 dialogue / text entries; the game's own fonts already have every Vietnamese letter). In Settings > Game select the Language row and press the right arrow until Tiếng Việt appears (after Korean). It takes over the game's unused Portuguese slot. No game file is modified. Made for build 1.2.12b and tested on the GOG build. Works with the trainer.",
          "summary_vi": "Proxy winmm.dll thêm tiếng Việt vào bộ chọn ngôn ngữ của game (569 chuỗi giao diện và 5.261 mục thoại / chữ; font có sẵn của game đã đủ mọi chữ cái tiếng Việt). Trong Settings > Game chọn dòng Language và bấm mũi tên phải cho tới khi hiện Tiếng Việt (sau Korean). Nó dùng lại ô ngôn ngữ thứ 9 chưa dùng của game (tiếng Bồ Đào Nha). Không sửa file game nào. Làm cho bản 1.2.12b và đã thử trên bản GOG. Dùng chung được với trainer."
        }
      },
      {
        "id": "guacamelee-stce",
        "title": "Guacamelee! STCE",
        "thumbnail": "assets/thumbnails/guacamelee-stce.jpg",
        "version": "v1.0.0",
        "engine": "Custom 2D C++ Engine",
        "injection": "Native Proxy DLL (dinput8.dll)",
        "tags": [
          "Metroidvania",
          "Brawler",
          "Native C++",
          "Has Translation"
        ],
        "hasTranslation": true,
        "translationName": "Vietnamese v1.0.0",
        "downloadUrl": "https://github.com/drak905/Drake-Trainer/raw/main/packages/Guacamelee-STCE-Trainer-v1.zip",
        "repoFolder": "trainers/08.Guacamelee-STCE",
        "description": "High-performance dinput8 proxy DLL hooking internal Luchador movement and currency routines. The uninstaller now also scans every drive to find the game.",
        "description_vi": "DLL proxy dinput8 hiệu năng cao, hook các hàm di chuyển của Luchador và hàm xử lý tiền tệ bên trong game. Trình gỡ cài đặt giờ cũng tự quét mọi ổ đĩa để tìm game.",
        "features": [
          "God Mode (F1)",
          "Infinite Stamina (F2)",
          "Add +10,000 Pesos (F3)",
          "Unlimited Money (F4)",
          "Unlimited Jump (F5)",
          "Move Speed x2 (F6)",
          "Show Entire Map + Items (F7)",
          "One-Hit Kill (F8)",
          "Infinite Intenso (F10)",
          "Game debug menu (F11)"
        ],
        "features_vi": [
          "Bất tử (F1)",
          "Thể lực vô hạn (F2)",
          "Cộng +10.000 Peso (F3)",
          "Tiền vô hạn (F4)",
          "Nhảy không giới hạn (F5)",
          "Tốc độ di chuyển x2 (F6)",
          "Hiện toàn bộ bản đồ + vật phẩm (F7)",
          "Hạ gục một đòn (F8)",
          "Intenso vô hạn (F10)",
          "Menu gỡ lỗi của game (F11)"
        ],
        "hotkeys": [
          {
            "key": "F1",
            "effect": "God Mode: No player takes damage (the game's own \"Players Invulnerable\" switch). Enemies are unaffected.",
            "effect_vi": "Bất tử: Người chơi không nhận sát thương (công tắc \"Players Invulnerable\" của game). Kẻ địch không bị ảnh hưởng."
          },
          {
            "key": "F2",
            "effect": "Infinite Stamina: Stamina / magic never runs out.",
            "effect_vi": "Thể lực vô hạn: Thể lực / phép không bao giờ cạn."
          },
          {
            "key": "F3",
            "effect": "Add +10,000 Pesos: Adds money through the game's own function (the game caps money at 100,000). Press repeatedly.",
            "effect_vi": "Cộng +10.000 Peso: Cộng tiền qua hàm của game (game giới hạn tiền ở 100.000). Bấm nhiều lần."
          },
          {
            "key": "F4",
            "effect": "Unlimited Money: Fills your money to 100,000 and makes shops and upgrades cost nothing.",
            "effect_vi": "Tiền vô hạn: Nạp tiền đầy 100.000 và làm cho cửa hàng, nâng cấp không tốn tiền."
          },
          {
            "key": "F5",
            "effect": "Unlimited Jump: Jump again in mid-air as often as you like, even before the double jump is unlocked.",
            "effect_vi": "Nhảy không giới hạn: Nhảy tiếp trên không bao nhiêu lần tùy ý, kể cả khi chưa mở khóa nhảy đôi."
          },
          {
            "key": "F6",
            "effect": "Move Speed x2: Juan runs and walks twice as fast. F9 cycles x2, x3, x4.",
            "effect_vi": "Tốc độ di chuyển x2: Juan chạy và đi nhanh gấp đôi. F9 đổi giữa x2, x3, x4."
          },
          {
            "key": "F7",
            "effect": "Show Entire Map + Items: Reveals the whole map of the area (rooms, chests, doors, collectibles). Press again to restore.",
            "effect_vi": "Hiện toàn bộ bản đồ + vật phẩm: Hiện toàn bộ bản đồ khu vực (phòng, rương, cửa, vật sưu tầm). Bấm lần nữa để trả lại."
          },
          {
            "key": "F8",
            "effect": "One-Hit Kill: Every hit on an enemy does 1000x damage. Off by default. Tested in logic only, not on a live enemy. Avoid on multi-phase bosses.",
            "effect_vi": "Hạ gục một đòn: Mỗi đòn lên kẻ địch gây sát thương gấp 1000 lần. Mặc định tắt. Mới kiểm tra bằng logic, chưa thử trên kẻ địch thật. Tránh dùng với trùm nhiều pha."
          },
          {
            "key": "F9",
            "effect": "Cycle speed: x2 / x3 / x4 for F6.",
            "effect_vi": "Đổi hệ số tốc độ: x2 / x3 / x4 cho F6."
          },
          {
            "key": "F10",
            "effect": "Infinite Intenso: Keeps the Intenso (Devil Trigger) bar full.",
            "effect_vi": "Intenso vô hạn: Giữ thanh Intenso (Devil Trigger) luôn đầy."
          },
          {
            "key": "F11",
            "effect": "Game debug menu: Unlocks the developers' hidden Debug Options entry in the pause menu.",
            "effect_vi": "Menu gỡ lỗi của game: Mở mục Debug Options ẩn của nhà phát triển trong menu tạm dừng."
          },
          {
            "key": "F12",
            "effect": "Panel: Show / hide the key list (green = on).",
            "effect_vi": "Bảng phím: Ẩn / hiện danh sách phím (xanh = bật)."
          }
        ],
        "store": "Epic Games",
        "steamUrl": "https://store.steampowered.com/app/275390",
        "gameBuild": "Epic build GuacSTCE_29-06-2023_16-43-23+66 (Game.exe 5,607,424 bytes, 32-bit)",
        "gameBuild_vi": "Bản Epic GuacSTCE_29-06-2023_16-43-23+66 (Game.exe 5.607.424 byte, 32-bit)",
        "tested": "README and test log: verified in the live game: money (+10,000 / 100,000 / free shops), unlimited jump, speed (13.6 to 25.1 units/s), full map reveal, god mode (synthetic hit test), hotkeys and overlay. One-hit kill is tested in logic only (no enemy was reachable in the test).",
        "tested_vi": "Nhật ký thử và README: đã kiểm chứng trong game thật: tiền (+10.000 / 100.000 / cửa hàng miễn phí), nhảy không giới hạn, tốc độ (13,6 lên 25,1 đơn vị/giây), hiện toàn bộ bản đồ, bất tử (thử đòn đánh giả lập), phím tắt và lớp hiển thị. Hạ gục một đòn mới kiểm bằng logic (lúc thử không có kẻ địch nào để đánh).",
        "warnings": [
          "Single-player and local co-op only. Needs the 32-bit game build and Windows 10/11.",
          "Cheats that give money or reveal the map change what the game writes to your save: back up Documents\\GuacameleeSTCE_EGS first.",
          "Antivirus may warn about the unsigned dinput8.dll. If a key conflicts with a Steam / Epic overlay shortcut (F12), change it in GuacTrainer.ini."
        ],
        "warnings_vi": [
          "Chỉ dùng khi chơi một mình hoặc co-op cục bộ. Cần bản game 32-bit và Windows 10/11.",
          "Cheat cộng tiền hoặc hiện bản đồ làm đổi dữ liệu game ghi vào bản lưu: hãy sao lưu Documents\\GuacameleeSTCE_EGS trước.",
          "Phần mềm diệt virus có thể cảnh báo dinput8.dll chưa ký. Nếu phím trùng phím tắt của lớp phủ Steam / Epic (F12), hãy đổi trong GuacTrainer.ini."
        ],
        "pack": {
          "version": "v1.0.0",
          "url": "https://github.com/drak905/Drake-Trainer/raw/main/packages/Guacamelee-STCE-Vietnamese-v1.zip",
          "summary": "Adds Tiếng Việt as a 7th language (menus, dialogue, tutorials, achievements, loading screen, Move List). Choose Options > Language. Only xdelta difference files are shipped: they turn your own Game.exe and misc.dat into the patched files and only fit the Epic build GuacSTCE_29-06-2023_16-43-23+66; the installer stops before changing anything on another build. Checked live: language list, main, pause, options, save and move-list screens and the HUD. Works with the trainer. Not tested on a Vietnamese Windows.",
          "summary_vi": "Thêm Tiếng Việt làm ngôn ngữ thứ 7 (menu, hội thoại, hướng dẫn, thành tựu, màn hình tải, Move List). Chọn Options > Language. Gói chỉ chứa các tệp chênh lệch xdelta: chúng biến Game.exe và misc.dat của chính bạn thành tệp đã vá và chỉ khớp với bản Epic GuacSTCE_29-06-2023_16-43-23+66; trình cài dừng trước khi đổi gì nếu là bản khác. Đã xem trực tiếp: danh sách ngôn ngữ, màn hình chính, tạm dừng, tùy chọn, lưu và danh sách chiêu, cùng HUD. Dùng chung được với trainer. Chưa thử trên Windows tiếng Việt."
        }
      },
      {
        "id": "gunslugs",
        "title": "Gunslugs",
        "thumbnail": "assets/thumbnails/gunslugs.jpg",
        "version": "v1.0.0",
        "engine": "Java 8 / LWJGL 2 (Packr)",
        "injection": "URLClassLoader Classpath Override",
        "tags": [
          "Run-and-Gun",
          "Retro",
          "Java / LWJGL",
          "Pixel HUD"
        ],
        "hasTranslation": false,
        "downloadUrl": "https://github.com/drak905/Drake-Trainer/releases/download/v1.0.0/Gunslugs-Trainer-v1.zip",
        "repoFolder": "trainers/09.Gunslugs",
        "description": "Packr ClassLoader prepend adding a pixel-art HUD, level radar ESP, and fixing legacy Win10/11 fullscreen crashes.",
        "description_vi": "Chèn ClassLoader của Packr thêm HUD pixel art, radar ESP toàn màn và sửa lỗi crash toàn màn hình trên Windows 10/11.",
        "features": [
          "God Mode (F1)",
          "Add +500 Coins (F2)",
          "Unlimited Money & Items (F3)",
          "Unlimited Jump (Jetpack) (F4)",
          "Move Speed x2 (F5)",
          "Show All Items on Map (ESP) (F6)",
          "One-Hit Kill (F7)",
          "Cycle Weapon (F8)"
        ],
        "features_vi": [
          "Bất tử (F1)",
          "Cộng +500 xu (F2)",
          "Tiền và vật phẩm vô hạn (F3)",
          "Nhảy không giới hạn (Jetpack) (F4)",
          "Tốc độ di chuyển x2 (F5)",
          "Hiện mọi vật phẩm trên bản đồ (ESP) (F6)",
          "Hạ gục một đòn (F7)",
          "Đổi vũ khí (F8)"
        ],
        "hotkeys": [
          {
            "key": "F1",
            "effect": "God Mode: Freezes HP and armor at max (200), blocks damage and death, prevents the continue countdown.",
            "effect_vi": "Bất tử: Giữ máu và giáp ở mức tối đa (200), chặn sát thương và cái chết, ngăn đếm ngược tiếp tục."
          },
          {
            "key": "F2",
            "effect": "Add +500 Coins: Adds 500 coins to the active player and to the saved profile.",
            "effect_vi": "Cộng +500 xu: Cộng 500 xu cho người chơi hiện tại và cho hồ sơ đã lưu."
          },
          {
            "key": "F3",
            "effect": "Unlimited Money & Items: Keeps coins at 9999 or more, ammo full, continues at 9 or more and tactical items stocked.",
            "effect_vi": "Tiền và vật phẩm vô hạn: Giữ xu từ 9999 trở lên, đạn đầy, số lần tiếp tục từ 9 trở lên và vật phẩm chiến thuật luôn đủ."
          },
          {
            "key": "F4",
            "effect": "Unlimited Jump (Jetpack): Infinite mid-air jumps and unlimited jetpack fuel.",
            "effect_vi": "Nhảy không giới hạn (Jetpack): Nhảy trên không vô hạn và nhiên liệu jetpack không giới hạn."
          },
          {
            "key": "F5",
            "effect": "Move Speed x2: Doubles horizontal speed while keeping control precise.",
            "effect_vi": "Tốc độ di chuyển x2: Nhân đôi tốc độ ngang mà vẫn điều khiển chính xác."
          },
          {
            "key": "F6",
            "effect": "Show All Items on Map (ESP): Draws colour-coded boxes and labels (coin, ammo, medkit, armor, pickup, shop).",
            "effect_vi": "Hiện mọi vật phẩm trên bản đồ (ESP): Vẽ khung và nhãn theo màu (xu, đạn, hộp cứu thương, giáp, vật nhặt, cửa hàng)."
          },
          {
            "key": "F7",
            "effect": "One-Hit Kill: Any enemy or boss dies as soon as it takes one point of damage.",
            "effect_vi": "Hạ gục một đòn: Mọi kẻ địch hoặc trùm chết ngay khi nhận một điểm sát thương."
          },
          {
            "key": "F8",
            "effect": "Cycle Weapon: Cycles through all 9 player weapons.",
            "effect_vi": "Đổi vũ khí: Đổi qua cả 9 vũ khí của người chơi."
          },
          {
            "key": "F9 / F10 / Ins",
            "effect": "Show / hide the trainer menu: Compact overlay in the top-left corner.",
            "effect_vi": "Ẩn / hiện menu trainer: Lớp hiển thị gọn ở góc trên bên trái."
          }
        ],
        "store": "GOG",
        "steamUrl": "https://store.steampowered.com/app/371890",
        "gameBuild": "GOG / Packr Windows build by OrangePixel",
        "gameBuild_vi": "Bản GOG / Packr cho Windows của OrangePixel",
        "tested": "No test result is recorded for this trainer in its README or the project test log (the README only describes an optional self-test mode).",
        "tested_vi": "Không có kết quả kiểm thử nào của trainer này trong README hoặc Nhật ký thử (README chỉ mô tả chế độ tự kiểm thử tùy chọn).",
        "warnings": [
          "gunslugs.exe and gunslugs.dat are not modified. The trainer is a JAR added in front of the game classpath through config.json (the original is kept as config.json.orig).",
          "Includes an engine fix for the Windows 10/11 fullscreen crash."
        ],
        "warnings_vi": [
          "gunslugs.exe và gunslugs.dat không bị sửa. Trainer là một tệp JAR được thêm vào đầu classpath của game qua config.json (bản gốc được giữ thành config.json.orig).",
          "Có kèm bản sửa lỗi game sập khi toàn màn hình trên Windows 10/11."
        ]
      },
      {
        "id": "gunslugs-2",
        "title": "Gunslugs 2",
        "thumbnail": "assets/thumbnails/gunslugs-2.jpg",
        "version": "v1.0.0",
        "engine": "Java 8 / LWJGL 2 (Packr)",
        "injection": "URLClassLoader Classpath Override",
        "tags": [
          "Run-and-Gun",
          "Retro",
          "Java / LWJGL",
          "Pixel HUD"
        ],
        "hasTranslation": false,
        "downloadUrl": "https://github.com/drak905/Drake-Trainer/releases/download/v1.0.0/Gunslugs2-Trainer-v1.zip",
        "repoFolder": "trainers/10.Gunslugs-2",
        "description": "Zero-binary-modification Packr classpath injection with arcade HUD and full objective tracking radar.",
        "description_vi": "Chèn classpath Packr mà không sửa file nhị phân, kèm HUD kiểu máy arcade và radar theo dõi toàn bộ mục tiêu.",
        "features": [
          "God Mode (F1)",
          "Add +500 Coins (F2)",
          "Unlimited Money & Items (F3)",
          "Unlimited Jump (F4)",
          "Move Speed x2 (F5)",
          "Show All Items on Map (ESP) (F6)",
          "One-Hit Kill (F7)",
          "Cycle Weapon (F8)"
        ],
        "features_vi": [
          "Bất tử (F1)",
          "Cộng +500 xu (F2)",
          "Tiền và vật phẩm vô hạn (F3)",
          "Nhảy không giới hạn (F4)",
          "Tốc độ di chuyển x2 (F5)",
          "Hiện mọi vật phẩm trên bản đồ (ESP) (F6)",
          "Hạ gục một đòn (F7)",
          "Đổi vũ khí (F8)"
        ],
        "hotkeys": [
          {
            "key": "F1",
            "effect": "God Mode: Infinite HP, full adrenaline and a permanent heavy shield.",
            "effect_vi": "Bất tử: Máu vô hạn, adrenaline đầy và khiên nặng vĩnh viễn."
          },
          {
            "key": "F2",
            "effect": "Add +500 Coins: Adds 500 coins to the run and saves the gain to the profile.",
            "effect_vi": "Cộng +500 xu: Cộng 500 xu cho ván chơi và lưu vào hồ sơ."
          },
          {
            "key": "F3",
            "effect": "Unlimited Money & Items: Locks coins at 9999 or more, unlocks the Ammo Extender and refills weapon ammo.",
            "effect_vi": "Tiền và vật phẩm vô hạn: Khóa xu từ 9999 trở lên, mở Ammo Extender và nạp đầy đạn vũ khí."
          },
          {
            "key": "F4",
            "effect": "Unlimited Jump: Infinite mid-air jumps and continuous flight while jump is held.",
            "effect_vi": "Nhảy không giới hạn: Nhảy trên không vô hạn và bay liên tục khi giữ phím nhảy."
          },
          {
            "key": "F5",
            "effect": "Move Speed x2: Doubles the horizontal speed cap and acceleration.",
            "effect_vi": "Tốc độ di chuyển x2: Nhân đôi giới hạn tốc độ ngang và gia tốc."
          },
          {
            "key": "F6",
            "effect": "Show All Items on Map (ESP): Draws colour-coded boxes and labels around items and objectives.",
            "effect_vi": "Hiện mọi vật phẩm trên bản đồ (ESP): Vẽ khung và nhãn theo màu quanh vật phẩm và mục tiêu."
          },
          {
            "key": "F7",
            "effect": "One-Hit Kill: Sets hostile enemies, turrets, crates and bosses to 1 health.",
            "effect_vi": "Hạ gục một đòn: Đặt kẻ địch, tháp pháo, thùng và trùm về 1 máu."
          },
          {
            "key": "F8",
            "effect": "Cycle Weapon: Cycles through all primary and special weapons.",
            "effect_vi": "Đổi vũ khí: Đổi qua mọi vũ khí chính và đặc biệt."
          },
          {
            "key": "F9 / F10 / Ins",
            "effect": "Hide / show the menu: Toggles the top-right trainer menu.",
            "effect_vi": "Ẩn / hiện menu: Bật / tắt menu trainer ở góc trên bên phải."
          }
        ],
        "store": "GOG",
        "steamUrl": "https://store.steampowered.com/app/340750",
        "gameBuild": "GOG / PC LibGDX build by OrangePixel",
        "gameBuild_vi": "Bản GOG / PC LibGDX của OrangePixel",
        "tested": "No test result is recorded for this trainer in its README or the project test log (the README only describes an optional self-test run by install.ps1 -SelfTest).",
        "tested_vi": "Không có kết quả kiểm thử nào của trainer này trong README hoặc Nhật ký thử (README chỉ mô tả lần tự kiểm thử tùy chọn qua install.ps1 -SelfTest).",
        "warnings": [
          "Gunslugs2.exe and Gunslugs2.jar are not modified. The trainer JAR is added in front of the classpath through app\\Gunslugs2.json."
        ],
        "warnings_vi": [
          "Gunslugs2.exe và Gunslugs2.jar không bị sửa. Tệp JAR của trainer được thêm vào đầu classpath qua app\\Gunslugs2.json."
        ]
      },
      {
        "id": "gunslugs-3-rogue-tactics",
        "title": "Gunslugs 3: Rogue Tactics",
        "thumbnail": "assets/thumbnails/gunslugs-3.jpg",
        "version": "v1.0.0",
        "engine": "Java 8 / LWJGL (Packr)",
        "injection": "URLClassLoader Classpath Override",
        "tags": [
          "Stealth-Action",
          "Roguelike",
          "Java / LWJGL",
          "Pixel HUD"
        ],
        "hasTranslation": false,
        "downloadUrl": "https://github.com/drak905/Drake-Trainer/releases/download/v1.0.0/Gunslugs3-Trainer-v1.zip",
        "repoFolder": "trainers/11.Gunslugs-3-Rogue-Tactics",
        "description": "Injected directly ahead of encrypted game dat files, featuring full stealth item tracking and instant mission clears.",
        "description_vi": "Chèn trực tiếp trước các file dat được mã hóa của game, có theo dõi vật phẩm ẩn và hoàn thành nhiệm vụ tức thì.",
        "features": [
          "God Mode (F1)",
          "Add Money & Resources (F2)",
          "Unlimited Money & Items (F3)",
          "Unlimited Jump (F4)",
          "Move Speed x2 (F5)",
          "Show All Items on Map (ESP) (F6)",
          "One-Hit Kill (F7)",
          "Cycle Weapon (F8)"
        ],
        "features_vi": [
          "Bất tử (F1)",
          "Cộng tiền và tài nguyên (F2)",
          "Tiền và vật phẩm vô hạn (F3)",
          "Nhảy không giới hạn (F4)",
          "Tốc độ di chuyển x2 (F5)",
          "Hiện mọi vật phẩm trên bản đồ (ESP) (F6)",
          "Hạ gục một đòn (F7)",
          "Đổi vũ khí (F8)"
        ],
        "hotkeys": [
          {
            "key": "F1",
            "effect": "God Mode: Toggle.",
            "effect_vi": "Bất tử: Bật / tắt."
          },
          {
            "key": "F2",
            "effect": "Add Money & Resources: +500 coins and +1 skill point per press.",
            "effect_vi": "Cộng tiền và tài nguyên: +500 xu và +1 điểm kỹ năng mỗi lần bấm."
          },
          {
            "key": "F3",
            "effect": "Unlimited Money & Items: Toggle.",
            "effect_vi": "Tiền và vật phẩm vô hạn: Bật / tắt."
          },
          {
            "key": "F4",
            "effect": "Unlimited Jump: Toggle.",
            "effect_vi": "Nhảy không giới hạn: Bật / tắt."
          },
          {
            "key": "F5",
            "effect": "Move Speed x2: Toggle.",
            "effect_vi": "Tốc độ di chuyển x2: Bật / tắt."
          },
          {
            "key": "F6",
            "effect": "Show All Items on Map (ESP): Toggle.",
            "effect_vi": "Hiện mọi vật phẩm trên bản đồ (ESP): Bật / tắt."
          },
          {
            "key": "F7",
            "effect": "One-Hit Kill: Toggle.",
            "effect_vi": "Hạ gục một đòn: Bật / tắt."
          },
          {
            "key": "F8",
            "effect": "Cycle Weapon: Cycles through all 19 weapons.",
            "effect_vi": "Đổi vũ khí: Đổi qua cả 19 vũ khí."
          },
          {
            "key": "F9 / F10 / Ins",
            "effect": "Trainer menu overlay: Show / hide, top-right corner.",
            "effect_vi": "Lớp menu trainer: Ẩn / hiện, ở góc trên bên phải."
          }
        ],
        "store": "GOG",
        "steamUrl": "https://store.steampowered.com/app/1012360",
        "gameBuild": "v1.0.10b (LibGDX / Packr desktop build)",
        "gameBuild_vi": "v1.0.10b (bản desktop LibGDX / Packr)",
        "tested": "Self-test report: PASS_READY_FOR_HUMAN, all 8 checks passed (god mode, add money, unlimited money and items, unlimited jump, speed x2, item ESP, one-hit kill, cycle weapon).",
        "tested_vi": "Báo cáo tự kiểm thử: PASS_READY_FOR_HUMAN, cả 8 mục đều đạt (bất tử, cộng tiền, tiền và vật phẩm vô hạn, nhảy không giới hạn, tốc độ x2, ESP vật phẩm, hạ gục một đòn, đổi vũ khí).",
        "warnings": [
          "gunslugs3.exe and gunslugs3.dat are not modified. The uninstaller restores config.json from config.json.orig."
        ],
        "warnings_vi": [
          "gunslugs3.exe và gunslugs3.dat không bị sửa. Trình gỡ khôi phục config.json từ config.json.orig."
        ]
      },
      {
        "id": "nine-years-of-shadows",
        "title": "9 Years of Shadows",
        "thumbnail": "assets/thumbnails/nine-years-of-shadows.jpg",
        "version": "v1.2.2",
        "engine": "Unity Mono",
        "injection": "BepInEx 5 + Harmony (winhttp.dll)",
        "tags": [
          "Metroidvania",
          "Pixel Art",
          "Unity",
          "BepInEx",
          "Has Translation"
        ],
        "hasTranslation": true,
        "translationName": "Vietnamese v1.0.0",
        "downloadUrl": "https://github.com/drak905/Drake-Trainer/releases/download/v1.0.0/NineYearsOfShadows-Trainer-v1.zip",
        "repoFolder": "trainers/12.Nine-Years-of-Shadows",
        "description": "Harmony patches surviving darkness zones, curse traps, and element gates with instant light crystal boosting.",
        "description_vi": "Các bản vá Harmony giúp vượt qua vùng bóng tối, bẫy nguyền rủa và cổng nguyên tố, kèm tăng tinh thể ánh sáng tức thì.",
        "features": [
          "God Mode (F1)",
          "Add Coins (F2)",
          "Infinite Money (F3)",
          "Unlimited Jump (F4)",
          "Speed x2 (F5)",
          "One-Hit Kill (F6)",
          "Infinite Magic (F7)",
          "Full Heal (F8)",
          "Reveal Map (F10)",
          "Items on Map (F11)",
          "Unlimited Items (F12)",
          "Walk Through Gates (Home)",
          "Walk Through Walls (End)"
        ],
        "features_vi": [
          "Bất tử (F1)",
          "Cộng xu (F2)",
          "Tiền vô hạn (F3)",
          "Nhảy không giới hạn (F4)",
          "Tốc độ x2 (F5)",
          "Hạ gục một đòn (F6)",
          "Phép vô hạn (F7)",
          "Hồi đầy máu (F8)",
          "Hiện bản đồ (F10)",
          "Vật phẩm trên bản đồ (F11)",
          "Vật phẩm vô hạn (F12)",
          "Đi xuyên cổng (Home)",
          "Đi xuyên tường (End)"
        ],
        "hotkeys": [
          {
            "key": "F1",
            "effect": "God Mode: No damage, no knock-back, cannot die from hits (enemies, projectiles, hazards). Toggle.",
            "effect_vi": "Bất tử: Không nhận sát thương, không bị đẩy lùi, không chết vì đòn đánh (kẻ địch, đạn, bẫy). Bật / tắt."
          },
          {
            "key": "F2",
            "effect": "Add Coins: +1000 coins (the game caps coins at 9999). One press.",
            "effect_vi": "Cộng xu: +1000 xu (game giới hạn xu ở 9999). Bấm một lần."
          },
          {
            "key": "F3",
            "effect": "Infinite Money: Coins are never spent (shops, upgrades, fast travel). Toggle.",
            "effect_vi": "Tiền vô hạn: Xu không bao giờ bị tiêu (cửa hàng, nâng cấp, dịch chuyển nhanh). Bật / tắt."
          },
          {
            "key": "F4",
            "effect": "Unlimited Jump: Jump again in mid-air, even before Double Jump is unlocked. Toggle.",
            "effect_vi": "Nhảy không giới hạn: Nhảy tiếp trên không, kể cả khi chưa mở khóa Double Jump. Bật / tắt."
          },
          {
            "key": "F5",
            "effect": "Speed x2: Walk and run speed multiplier. Toggle.",
            "effect_vi": "Tốc độ x2: Hệ số tốc độ đi và chạy. Bật / tắt."
          },
          {
            "key": "F6",
            "effect": "One-Hit Kill: Every hit on a regular enemy deals 99999 damage. Bosses, mid-bosses and their parts are not affected. Toggle.",
            "effect_vi": "Hạ gục một đòn: Mỗi đòn lên kẻ địch thường gây 99999 sát thương. Trùm, trùm phụ và các bộ phận của chúng không bị ảnh hưởng. Bật / tắt."
          },
          {
            "key": "F7",
            "effect": "Infinite Magic: The magic / shield bar and Apino shots never run out. Toggle.",
            "effect_vi": "Phép vô hạn: Thanh phép / khiên và đạn Apino không bao giờ cạn. Bật / tắt."
          },
          {
            "key": "F8",
            "effect": "Full Heal: Restores health and magic. One press.",
            "effect_vi": "Hồi đầy máu: Hồi đầy máu và phép. Bấm một lần."
          },
          {
            "key": "F9",
            "effect": "Show / hide overlay: Status panel in the top-left corner.",
            "effect_vi": "Ẩn / hiện lớp hiển thị: Bảng trạng thái ở góc trên bên trái."
          },
          {
            "key": "F10",
            "effect": "Reveal Map: Every known room shows on the pause map. Toggle.",
            "effect_vi": "Hiện bản đồ: Mọi phòng đã biết hiện trên bản đồ tạm dừng. Bật / tắt."
          },
          {
            "key": "F11",
            "effect": "Items on Map: Marks every uncollected item of every area on the pause map. Toggle.",
            "effect_vi": "Vật phẩm trên bản đồ: Đánh dấu mọi vật phẩm chưa nhặt của mọi khu vực trên bản đồ tạm dừng. Bật / tắt."
          },
          {
            "key": "F12",
            "effect": "Unlimited Items: No currency or material is ever spent; notes and pieces are topped up to 99. Toggle.",
            "effect_vi": "Vật phẩm vô hạn: Không tiền tệ hay nguyên liệu nào bị tiêu; ghi chú và mảnh được nạp lên 99. Bật / tắt."
          },
          {
            "key": "Home",
            "effect": "Walk Through Gates: Walk through closed gates; the gates stay closed and your save is not changed. Toggle.",
            "effect_vi": "Đi xuyên cổng: Đi xuyên cổng đang đóng; cổng vẫn đóng và bản lưu không đổi. Bật / tắt."
          },
          {
            "key": "End",
            "effect": "Walk Through Walls: Walk through destructible crystal walls and fake walls without breaking them. Toggle.",
            "effect_vi": "Đi xuyên tường: Đi xuyên tường tinh thể phá được và tường giả mà không phá chúng. Bật / tắt."
          },
          {
            "key": "Delete",
            "effect": "Unstick: Emergency: gives control back if a cutscene or boss outro left you unable to act.",
            "effect_vi": "Gỡ kẹt: Khẩn cấp: trả lại điều khiển nếu cảnh phim hoặc đoạn kết trùm khiến bạn không hành động được."
          },
          {
            "key": "Insert",
            "effect": "Save diagnostics: Writes NysTrainer_diag.txt into the game folder.",
            "effect_vi": "Ghi chẩn đoán: Ghi NysTrainer_diag.txt vào thư mục game."
          }
        ],
        "store": "GOG",
        "steamUrl": "https://store.steampowered.com/app/1402120",
        "gameBuild": "GOG v1.0.41 (Unity 2022.3.28 Mono, Windows x64)",
        "gameBuild_vi": "GOG v1.0.41 (Unity 2022.3.28 Mono, Windows x64)",
        "tested": "README: last verified on GOG v1.0.41 with a 12/12 self-test pass (god mode, one-hit kill, add money, infinite money, speed, unlimited jump, infinite magic, unlimited items, reveal map and more). Test log (v1): live checks of coins, speed and air jumps.",
        "tested_vi": "README: kiểm chứng gần nhất trên GOG v1.0.41 với tự kiểm thử 12/12 đạt (bất tử, hạ gục một đòn, cộng tiền, tiền vô hạn, tốc độ, nhảy không giới hạn, phép vô hạn, vật phẩm vô hạn, hiện bản đồ và các mục khác). Nhật ký thử (v1): kiểm tra trực tiếp xu, tốc độ và nhảy trên không.",
        "warnings": [
          "Single-player / offline only.",
          "Coins, notes and pieces you add live in the game wallet and are written to the save at the next save.",
          "One-Hit Kill does not affect bosses, mid-bosses or their parts. If you get stuck after a boss, press Delete (Unstick).",
          "Antivirus may quarantine winhttp.dll."
        ],
        "warnings_vi": [
          "Chỉ dùng offline, chơi một mình.",
          "Xu, ghi chú và mảnh bạn cộng nằm trong ví của game và được ghi vào bản lưu ở lần lưu kế tiếp.",
          "Hạ gục một đòn không ảnh hưởng tới trùm, trùm phụ hay các bộ phận của chúng. Nếu bị kẹt sau trận trùm, hãy bấm Delete (Gỡ kẹt).",
          "Phần mềm diệt virus có thể cách ly winhttp.dll."
        ],
        "pack": {
          "version": "v1.0.0",
          "url": "https://github.com/drak905/Drake-Trainer/releases/download/v1.0.0/NineYearsOfShadows-Vietnamese-v1.zip",
          "summary": "BepInEx plugin that adds Vietnamese to the game's own language selector: 839 UI texts and all 1,488 spoken dialogue lines (27 conversations). Choose OPTIONS > GAME > LANGUAGE > Tiếng Việt (last entry), then move to another row to confirm. While Vietnamese is on, the game fonts are switched to Noto Sans (OFL). No game file is modified; shares BepInEx with the trainer. Built and tested on GOG v1.0.41: self-test 17/17 passed and the main screens and a dialogue box were seen in game. Not checked one by one: every dialogue line and card.",
          "summary_vi": "Plugin BepInEx thêm tiếng Việt vào bộ chọn ngôn ngữ của chính game: 839 chuỗi giao diện và đủ 1.488 câu thoại (27 đoạn hội thoại). Chọn OPTIONS > GAME > LANGUAGE > Tiếng Việt (mục cuối), rồi di chuyển xuống dòng khác để xác nhận. Khi chọn tiếng Việt, font của game được đổi sang Noto Sans (OFL). Không sửa file game nào; dùng chung BepInEx với trainer. Làm và thử trên GOG v1.0.41: tự kiểm thử 17/17 đạt, đã xem các màn hình chính và một hộp thoại trong game. Chưa kiểm từng cái: mọi câu thoại và thẻ."
        }
      },
      {
        "id": "ogu-and-the-secret-forest",
        "title": "Ogu & the Secret Forest",
        "thumbnail": "assets/thumbnails/ogu-and-the-secret-forest.jpg",
        "version": "v1.0.0",
        "engine": "Unity Mono",
        "injection": "BepInEx 5 + Harmony (winhttp.dll)",
        "tags": [
          "Adventure",
          "Puzzle",
          "Unity",
          "BepInEx"
        ],
        "hasTranslation": false,
        "downloadUrl": "https://github.com/drak905/Drake-Trainer/releases/download/v1.0.0/Ogu-Trainer-v1.zip",
        "repoFolder": "trainers/13.Ogu-and-the-Secret-Forest",
        "description": "Lightweight Unity Mono BepInEx plugin unlocking infinite stamina rolls, heart locks, and insect currency injection.",
        "description_vi": "Plugin BepInEx nhẹ cho Unity Mono: lăn không tốn thể lực, khóa tim và thêm tiền tệ côn trùng.",
        "features": [
          "God Mode (F1)",
          "Add Money (F2)",
          "Infinite Money (F3)",
          "Speed x2 (F4)",
          "No Cooldowns (F5)",
          "One-Hit Kill (F6)",
          "Full Heal (F7)"
        ],
        "features_vi": [
          "Bất tử (F1)",
          "Cộng tiền (F2)",
          "Tiền vô hạn (F3)",
          "Tốc độ x2 (F4)",
          "Không hồi chiêu (F5)",
          "Hạ gục một đòn (F6)",
          "Hồi đầy máu (F7)"
        ],
        "hotkeys": [
          {
            "key": "F1",
            "effect": "God Mode: Ogu takes no damage. Toggle.",
            "effect_vi": "Bất tử: Ogu không nhận sát thương. Bật / tắt."
          },
          {
            "key": "F2",
            "effect": "Add Money: +10,000 gold (the game caps it at 999,999). One press.",
            "effect_vi": "Cộng tiền: +10.000 vàng (game giới hạn ở 999.999). Bấm một lần."
          },
          {
            "key": "F3",
            "effect": "Infinite Money: Gold locked at max and purchases cost nothing. Toggle.",
            "effect_vi": "Tiền vô hạn: Vàng khóa ở mức tối đa và mua đồ không tốn tiền. Bật / tắt."
          },
          {
            "key": "F4",
            "effect": "Speed x2: Walk, run and roll speed. Toggle.",
            "effect_vi": "Tốc độ x2: Tốc độ đi, chạy và lăn. Bật / tắt."
          },
          {
            "key": "F5",
            "effect": "No Cooldowns: Unlimited roll / dodge, hat skills and consumable cooldowns. The game is top-down with no jump button, so this is the equivalent of unlimited jump. Toggle.",
            "effect_vi": "Không hồi chiêu: Lăn / né, kỹ năng mũ và hồi chiêu vật phẩm không giới hạn. Game nhìn từ trên xuống và không có nút nhảy, nên đây là bản tương đương của nhảy không giới hạn. Bật / tắt."
          },
          {
            "key": "F6",
            "effect": "One-Hit Kill: Enemies hit by Ogu die instantly. Toggle.",
            "effect_vi": "Hạ gục một đòn: Kẻ địch bị Ogu đánh trúng chết ngay. Bật / tắt."
          },
          {
            "key": "F7",
            "effect": "Full Heal: One press.",
            "effect_vi": "Hồi đầy máu: Bấm một lần."
          },
          {
            "key": "F8",
            "effect": "Show / hide overlay: Status overlay in the top-left corner.",
            "effect_vi": "Ẩn / hiện lớp hiển thị: Lớp trạng thái ở góc trên bên trái."
          }
        ],
        "store": "Epic Games",
        "steamUrl": "https://store.steampowered.com/app/1985960",
        "gameBuild": "v1.2.2 (Unity 2022.3.19 Mono, Windows x64, Epic build)",
        "gameBuild_vi": "v1.2.2 (Unity 2022.3.19 Mono, Windows x64, bản Epic)",
        "tested": "Test log (v1): self-test gates 1 to 4 passed live (HUD gold went 0 to 10000 after F2).",
        "tested_vi": "Nhật ký thử (v1): các mốc tự kiểm thử 1 đến 4 đạt khi chạy thật (vàng trên HUD từ 0 lên 10000 sau F2).",
        "warnings": [
          "Single-player / offline only.",
          "Gold changes are written to the save like normal gameplay: back up your save before using Infinite Money.",
          "An Epic sign-in window may appear when OguForest.exe is started directly: close it, or start from the Epic Games launcher.",
          "Antivirus may quarantine winhttp.dll."
        ],
        "warnings_vi": [
          "Chỉ dùng offline, chơi một mình.",
          "Thay đổi vàng được ghi vào bản lưu như khi chơi bình thường: hãy sao lưu bản lưu trước khi dùng Tiền vô hạn.",
          "Cửa sổ đăng nhập Epic có thể hiện khi chạy thẳng OguForest.exe: hãy đóng nó, hoặc mở game từ Epic Games launcher.",
          "Phần mềm diệt virus có thể cách ly winhttp.dll."
        ]
      },
      {
        "id": "shogun-showdown",
        "title": "Shogun Showdown",
        "thumbnail": "assets/thumbnails/shogun-showdown.jpg",
        "version": "v1.0.0",
        "engine": "Unity 2021 Mono",
        "injection": "BepInEx 5.4.23 + HarmonyX",
        "tags": [
          "Turn-Based",
          "Deckbuilder",
          "Roguelike",
          "Unity",
          "BepInEx"
        ],
        "hasTranslation": false,
        "downloadUrl": "https://github.com/drak905/Drake-Trainer/releases/download/v1.0.0/ShogunShowdown-Trainer-v1.zip",
        "repoFolder": "trainers/14.Shogun-Showdown",
        "description": "Comprehensive HarmonyX plugin with tile cooldown zeroing, infinite potion uses, and instant full sector map reveal.",
        "description_vi": "Plugin HarmonyX toàn diện: đưa hồi chiêu ô về 0, dùng thuốc vô hạn và hiện toàn bộ bản đồ khu vực ngay lập tức.",
        "features": [
          "God Mode (F1)",
          "Add Coins +100 (F2)",
          "Infinite Money (F3)",
          "Unlimited Special Move (F4)",
          "Game Speed x2 (F5)",
          "Move Distance x2 (F6)",
          "One-Hit Kill (F7)",
          "No Tile Cooldown (F8)",
          "Infinite Consumables (F9)",
          "Reveal Map (F10)",
          "Full Heal (F11)",
          "Add Meta Currency +100 (PageUp)",
          "Give next consumable (PageDown)"
        ],
        "features_vi": [
          "Bất tử (F1)",
          "Cộng +100 xu (F2)",
          "Tiền vô hạn (F3)",
          "Chiêu đặc biệt không giới hạn (F4)",
          "Tốc độ game x2 (F5)",
          "Quãng di chuyển x2 (F6)",
          "Hạ gục một đòn (F7)",
          "Ô bài không hồi chiêu (F8)",
          "Vật phẩm tiêu hao vô hạn (F9)",
          "Hiện bản đồ (F10)",
          "Hồi đầy máu (F11)",
          "Cộng +100 tiền meta (PageUp)",
          "Nhận vật phẩm tiêu hao kế tiếp (PageDown)"
        ],
        "hotkeys": [
          {
            "key": "F1",
            "effect": "God Mode: The hero takes no damage (attacks, poison, collisions, HP-priced shop items). Toggle.",
            "effect_vi": "Bất tử: Anh hùng không nhận sát thương (đòn đánh, độc, va chạm, món hàng tính bằng máu). Bật / tắt."
          },
          {
            "key": "F2",
            "effect": "Add Coins +100: The game caps coins at 999. One press.",
            "effect_vi": "Cộng +100 xu: Game giới hạn xu ở 999. Bấm một lần."
          },
          {
            "key": "F3",
            "effect": "Infinite Money: Coins locked at 999 and every shop price (coins and meta currency) is free. Toggle.",
            "effect_vi": "Tiền vô hạn: Xu khóa ở 999 và mọi giá cửa hàng (xu và tiền meta) đều miễn phí. Bật / tắt."
          },
          {
            "key": "F4",
            "effect": "Unlimited Special Move: The hero's special move (Wanderer swap, dashes, jumps) never goes on cooldown. Toggle.",
            "effect_vi": "Chiêu đặc biệt không giới hạn: Chiêu đặc biệt của anh hùng (đổi chỗ của Wanderer, lướt, nhảy) không bao giờ hồi chiêu. Bật / tắt."
          },
          {
            "key": "F5",
            "effect": "Game Speed x2: Animations and enemy turns play twice as fast. Toggle.",
            "effect_vi": "Tốc độ game x2: Hoạt ảnh và lượt của kẻ địch chạy nhanh gấp đôi. Bật / tắt."
          },
          {
            "key": "F6",
            "effect": "Move Distance x2: The hero moves two cells per move action. Toggle.",
            "effect_vi": "Quãng di chuyển x2: Anh hùng đi hai ô mỗi lần di chuyển. Bật / tắt."
          },
          {
            "key": "F7",
            "effect": "One-Hit Kill: Any enemy the hero hits dies (shields are stripped first). Toggle.",
            "effect_vi": "Hạ gục một đòn: Kẻ địch nào bị anh hùng đánh trúng đều chết (khiên bị gỡ trước). Bật / tắt."
          },
          {
            "key": "F8",
            "effect": "No Tile Cooldown: A played tile is recharged immediately. Toggle.",
            "effect_vi": "Ô bài không hồi chiêu: Ô bài đã dùng được nạp lại ngay. Bật / tắt."
          },
          {
            "key": "F9",
            "effect": "Infinite Consumables: Potions are not used up and can be used again. Toggle.",
            "effect_vi": "Vật phẩm tiêu hao vô hạn: Thuốc không bị dùng hết và dùng lại được. Bật / tắt."
          },
          {
            "key": "F10",
            "effect": "Reveal Map: Removes the fog from every map location. Toggle.",
            "effect_vi": "Hiện bản đồ: Xóa sương mù ở mọi địa điểm trên bản đồ. Bật / tắt."
          },
          {
            "key": "F11",
            "effect": "Full Heal: One press.",
            "effect_vi": "Hồi đầy máu: Bấm một lần."
          },
          {
            "key": "PageUp",
            "effect": "Add Meta Currency +100: The unlock currency; saved with your profile.",
            "effect_vi": "Cộng +100 tiền meta: Tiền mở khóa; được lưu vào hồ sơ."
          },
          {
            "key": "PageDown",
            "effect": "Give next consumable: Cycles through all 8 types; needs a free slot.",
            "effect_vi": "Nhận vật phẩm tiêu hao kế tiếp: Đổi qua cả 8 loại; cần một ô trống."
          },
          {
            "key": "Insert",
            "effect": "Show / hide overlay",
            "effect_vi": "Ẩn / hiện lớp hiển thị"
          }
        ],
        "store": "Epic Games",
        "steamUrl": "https://store.steampowered.com/app/2084000",
        "gameBuild": "Build 1.0.2.3 (Unity 2021.3.45 Mono, Windows x64, Epic build)",
        "gameBuild_vi": "Build 1.0.2.3 (Unity 2021.3.45 Mono, Windows x64, bản Epic)",
        "tested": "README: last verified 2026-11-03 on the real game (Wanderer hero): 12 of 12 self-test checks passed, including one-hit kill on a live enemy (HP 2 to 0 from a 1-damage hit).",
        "tested_vi": "README: kiểm chứng gần nhất ngày 03/11/2026 trên game thật (anh hùng Wanderer): đạt 12 trên 12 mục tự kiểm thử, gồm hạ gục một đòn trên kẻ địch thật (máu 2 xuống 0 từ đòn 1 sát thương).",
        "warnings": [
          "Single-player / offline only.",
          "Coins and meta currency changes are written to your save like normal gameplay: back up your save folder before using Infinite Money.",
          "Antivirus may quarantine winhttp.dll."
        ],
        "warnings_vi": [
          "Chỉ dùng offline, chơi một mình.",
          "Thay đổi xu và tiền meta được ghi vào bản lưu như khi chơi bình thường: hãy sao lưu thư mục bản lưu trước khi dùng Tiền vô hạn.",
          "Phần mềm diệt virus có thể cách ly winhttp.dll."
        ]
      },
      {
        "id": "voidwrought",
        "title": "Voidwrought",
        "thumbnail": "assets/thumbnails/voidwrought.jpg",
        "version": "v1.0.0",
        "engine": "Unity Mono",
        "injection": "BepInEx 5 + Harmony (winhttp.dll)",
        "tags": [
          "Metroidvania",
          "Cosmic Horror",
          "Unity",
          "BepInEx",
          "Has Translation"
        ],
        "hasTranslation": true,
        "translationName": "Vietnamese v1.0.0",
        "downloadUrl": "https://github.com/drak905/Drake-Trainer/releases/download/v1.0.0/Voidwrought-Trainer-v1.zip",
        "repoFolder": "trainers/15.Voidwrought",
        "description": "Harmony runtime hook for seamless ichor healing, unlimited air dashes, and void soul multiplication.",
        "description_vi": "Hook Harmony lúc chạy cho phép hồi máu bằng ichor liền mạch, lướt trên không không giới hạn và nhân đôi linh hồn hư không.",
        "features": [
          "God Mode (F1)",
          "Add Money (F2)",
          "Infinite Money + Items (F3)",
          "Unlimited Jump (F4)",
          "Speed x2 (F5)",
          "One-Hit Kill (F6)",
          "Full Heal (F7)",
          "Infinite Flasks + Charges (F8)",
          "Show Items (F9)",
          "Reveal Whole Map (F10)",
          "Noclip (F11)",
          "Fill material / currency stacks (Home)",
          "Unlock every relic and crest (End)"
        ],
        "features_vi": [
          "Bất tử (F1)",
          "Cộng tiền (F2)",
          "Tiền + vật phẩm vô hạn (F3)",
          "Nhảy không giới hạn (F4)",
          "Tốc độ x2 (F5)",
          "Hạ gục một đòn (F6)",
          "Hồi đầy máu (F7)",
          "Bình và năng lượng vô hạn (F8)",
          "Hiện vật phẩm (F9)",
          "Hiện toàn bộ bản đồ (F10)",
          "Xuyên vật cản (F11)",
          "Nạp đầy nguyên liệu / tiền (Home)",
          "Mở khóa mọi di vật và huy hiệu (End)"
        ],
        "hotkeys": [
          {
            "key": "F1",
            "effect": "God Mode: No HP loss from any source. Spikes and pits still put you back on the last safe ground, like vanilla. Toggle.",
            "effect_vi": "Bất tử: Không mất máu từ bất kỳ nguồn nào. Gai và hố vẫn đưa bạn về chỗ an toàn cuối cùng như game gốc. Bật / tắt."
          },
          {
            "key": "F2",
            "effect": "Add Money: +10,000 Ichor and +1,000 Trace Metal (clamped by the game's 99,999 cap). One press.",
            "effect_vi": "Cộng tiền: +10.000 Ichor và +1.000 Trace Metal (bị giới hạn bởi mức tối đa 99.999 của game). Bấm một lần."
          },
          {
            "key": "F3",
            "effect": "Infinite Money + Items: Every purchase, crafting cost, upgrade and cost check is free; Ichor and Trace Metal are kept at the cap. Toggle.",
            "effect_vi": "Tiền + vật phẩm vô hạn: Mọi giao dịch mua, chi phí chế tạo, nâng cấp và kiểm tra chi phí đều miễn phí; Ichor và Trace Metal được giữ ở mức tối đa. Bật / tắt."
          },
          {
            "key": "F4",
            "effect": "Unlimited Jump: Endless air jumps, even before you find Double Jump. Toggle.",
            "effect_vi": "Nhảy không giới hạn: Nhảy trên không vô tận, kể cả khi chưa tìm được Double Jump. Bật / tắt."
          },
          {
            "key": "F5",
            "effect": "Speed x2: Run speed. PageUp cycles x2, x3, x4, x1.5. Toggle.",
            "effect_vi": "Tốc độ x2: Tốc độ chạy. PageUp đổi giữa x2, x3, x4, x1,5. Bật / tắt."
          },
          {
            "key": "F6",
            "effect": "One-Hit Kill: Every hit on an enemy takes its remaining HP, so a boss dies on the first hit. Toggle.",
            "effect_vi": "Hạ gục một đòn: Mỗi đòn lên kẻ địch lấy hết máu còn lại, nên trùm chết ngay đòn đầu. Bật / tắt."
          },
          {
            "key": "F7",
            "effect": "Full Heal: HP, heal flasks (Salt) and relic charges. One press.",
            "effect_vi": "Hồi đầy máu: Máu, bình hồi máu (Salt) và năng lượng di vật. Bấm một lần."
          },
          {
            "key": "F8",
            "effect": "Infinite Flasks + Charges: Heal flasks and relic energy are never spent. Toggle.",
            "effect_vi": "Bình và năng lượng vô hạn: Bình hồi máu và năng lượng di vật không bao giờ bị tiêu. Bật / tắt."
          },
          {
            "key": "F9",
            "effect": "Show Items: Markers for uncollected pickups, secrets and lore stones in the current room, with distance. Toggle.",
            "effect_vi": "Hiện vật phẩm: Đánh dấu vật nhặt chưa lấy, bí mật và bia truyền thuyết trong phòng hiện tại, kèm khoảng cách. Bật / tắt."
          },
          {
            "key": "F10",
            "effect": "Reveal Whole Map: Uses the game's own map_complete. One press.",
            "effect_vi": "Hiện toàn bộ bản đồ: Dùng map_complete của chính game. Bấm một lần."
          },
          {
            "key": "F11",
            "effect": "Noclip: Free-fly with the direction keys (the game's own debug noclip). Toggle.",
            "effect_vi": "Xuyên vật cản: Bay tự do bằng phím di chuyển (noclip gỡ lỗi của chính game). Bật / tắt."
          },
          {
            "key": "F12",
            "effect": "Show / hide overlay",
            "effect_vi": "Ẩn / hiện lớp hiển thị"
          },
          {
            "key": "Home",
            "effect": "Fill material / currency stacks: Fills all material and currency stacks to their cap (not upgrade levels or story counters). One press.",
            "effect_vi": "Nạp đầy nguyên liệu / tiền: Nạp đầy mọi chồng nguyên liệu và tiền đến mức tối đa (không gồm cấp nâng cấp hay bộ đếm cốt truyện). Bấm một lần."
          },
          {
            "key": "End",
            "effect": "Unlock every relic and crest: Equip them in the menu. One press.",
            "effect_vi": "Mở khóa mọi di vật và huy hiệu: Trang bị trong menu. Bấm một lần."
          }
        ],
        "store": "Epic Games",
        "steamUrl": "https://store.steampowered.com/app/2014550",
        "gameBuild": "Epic build Win.1.1.33 (Unity 2021.3.39 Mono, DirectX 11, Windows x64)",
        "gameBuild_vi": "Bản Epic Win.1.1.33 (Unity 2021.3.39 Mono, DirectX 11, Windows x64)",
        "tested": "Test log (v1): self-test 11/11 passed on a live save; real F-key presses and item markers were seen in game. Not verified live: one-hit kill and god mode against a real enemy hit, and the live noclip toggle.",
        "tested_vi": "Nhật ký thử (v1): tự kiểm thử 11/11 đạt trên bản lưu thật; đã thấy phím F thật và dấu vật phẩm trong game. Chưa kiểm chứng trực tiếp: hạ gục một đòn và bất tử với đòn đánh của kẻ địch thật, và bật / tắt noclip trực tiếp.",
        "warnings": [
          "Single-player / offline only. Hotkeys only work while a save is loaded.",
          "Money, materials, relics and the revealed map change your real data and are written at the next save. Epic cloud sync may ask which save to keep.",
          "If a boss fight scripts phases from its HP, switch One-Hit Kill off for that fight.",
          "An \"Epic Games sign-in\" window can pop up: that is the Epic overlay, not the trainer. Close it or start from the Epic launcher."
        ],
        "warnings_vi": [
          "Chỉ dùng offline, chơi một mình. Phím tắt chỉ hoạt động khi đã nạp bản lưu.",
          "Tiền, nguyên liệu, di vật và bản đồ đã hiện làm đổi dữ liệu thật và được ghi ở lần lưu kế tiếp. Đồng bộ đám mây Epic có thể hỏi giữ bản lưu nào.",
          "Nếu trận trùm điều khiển các pha theo máu, hãy tắt Hạ gục một đòn trong trận đó.",
          "Cửa sổ \"Epic Games sign-in\" có thể hiện lên: đó là lớp phủ Epic, không phải trainer. Hãy đóng nó hoặc mở game từ Epic launcher."
        ],
        "pack": {
          "version": "v1.0.0",
          "url": "https://github.com/drak905/Drake-Trainer/releases/download/v1.0.0/Voidwrought-Vietnamese-v1.zip",
          "summary": "BepInEx plugin that adds Vietnamese as a 12th language: all 1,802 game texts (menus, HUD, dialogue, lore, journal, relics, credits), with Noto Sans fonts for the stacked Vietnamese vowels. In Settings > Game > Language press Right until Tiếng Việt (last entry, after Hungarian). No game file is modified. Epic build Win.1.1.33: self-test 13/13 passed and screenshots were taken; not checked: every individual dialogue line, and very tight labels may crowd. Uninstall sets the saved language back to English.",
          "summary_vi": "Plugin BepInEx thêm tiếng Việt làm ngôn ngữ thứ 12: đủ 1.802 đoạn chữ (menu, HUD, hội thoại, truyện, nhật ký, di vật, credits), kèm font Noto Sans cho các nguyên âm chồng dấu. Trong Settings > Game > Language bấm mũi tên phải cho tới Tiếng Việt (mục cuối, sau Hungarian). Không sửa file game nào. Bản Epic Win.1.1.33: tự kiểm thử 13/13 đạt và đã chụp ảnh; chưa kiểm: từng câu thoại, và các nhãn rất chật có thể bị chen. Khi gỡ, ngôn ngữ đã lưu được đặt lại thành English."
        }
      },
      {
        "id": "wizard-of-legend",
        "title": "Wizard of Legend",
        "thumbnail": "assets/thumbnails/wizard-of-legend.jpg",
        "version": "v1.0.0",
        "engine": "Unity Mono",
        "injection": "Mono.Cecil IL Injector",
        "tags": [
          "Roguelike",
          "Spellcasting",
          "Unity",
          "IL Injector",
          "Has Translation"
        ],
        "hasTranslation": true,
        "downloadUrl": "https://github.com/drak905/Drake-Trainer/raw/main/packages/WizardofLegend-Trainer-v1.zip",
        "repoFolder": "trainers/16.Wizard-of-Legend",
        "description": "Non-destructive IL injection calling InitDebugOptions directly on game update, unlocking full developer tools. The installer now also finds the game in F:\\EpicGames.",
        "description_vi": "Chèn IL không phá hủy, gọi trực tiếp InitDebugOptions mỗi lần game cập nhật để mở toàn bộ công cụ nhà phát triển. Trình cài đặt giờ cũng tìm game trong F:\\EpicGames.",
        "features": [
          "Unlocks Native Developer Debug Menu (Backspace)",
          "God Mode (2)",
          "Max Difficulty (1)",
          "Slow-Motion Speeds (3)",
          "Fullscreen Minimap (4)",
          "+9999 Gold & +999 Chaos Gems",
          "Wrath of Developer (Kill All)"
        ],
        "features_vi": [
          "Mở menu Debug gốc của nhà phát triển (Backspace)",
          "Bất tử (2)",
          "Độ khó tối đa (1)",
          "Các mức quay chậm (3)",
          "Bản đồ thu nhỏ toàn màn hình (4)",
          "+9999 vàng và +999 Chaos Gem",
          "Cơn thịnh nộ của nhà phát triển (diệt tất cả)"
        ],
        "hotkeys": [
          {
            "key": "Backspace",
            "effect": "Toggle Developer Debug Menu UI",
            "effect_vi": "Bật/tắt giao diện menu Debug của nhà phát triển"
          },
          {
            "key": "1",
            "effect": "Toggle Max Difficulty",
            "effect_vi": "Bật/tắt độ khó tối đa"
          },
          {
            "key": "2",
            "effect": "Toggle God Mode (Invincibility)",
            "effect_vi": "Bật/tắt Bất tử (vô địch)"
          },
          {
            "key": "3",
            "effect": "Cycle Slow-Motion Speeds (0.25x, 0.5x, 1x)",
            "effect_vi": "Đổi mức quay chậm (0,25x, 0,5x, 1x)"
          },
          {
            "key": "4",
            "effect": "Toggle Fullscreen Minimap",
            "effect_vi": "Bật/tắt bản đồ thu nhỏ toàn màn hình"
          },
          {
            "key": "- / =",
            "key_vi": "- / =",
            "effect": "Camera Zoom Out / In",
            "effect_vi": "Thu nhỏ / phóng to camera"
          },
          {
            "key": "Menu Action",
            "key_vi": "Thao tác trong menu",
            "effect": "+9999 Gold & +999 Chaos Gems",
            "effect_vi": "+9999 vàng và +999 Chaos Gem"
          },
          {
            "key": "Menu Action",
            "key_vi": "Thao tác trong menu",
            "effect": "Wrath of Developer (Instant kill all screen enemies)",
            "effect_vi": "Cơn thịnh nộ của nhà phát triển (diệt ngay mọi kẻ địch trên màn hình)"
          },
          {
            "key": "Menu Action",
            "key_vi": "Thao tác trong menu",
            "effect": "Unlock All Spells, Relics, and Robes",
            "effect_vi": "Mở khóa mọi phép thuật, di vật và áo choàng"
          }
        ],
        "translationName": "Vietnamese v1.0.0",
        "store": "Epic Games",
        "steamUrl": "https://store.steampowered.com/app/445980",
        "gameBuild": "Epic build (Unity Mono, x64); tested with Assembly-CSharp.dll SHA-256 31128C4F...E877 (debug menu) and 19DDE25A...E138 (original)",
        "gameBuild_vi": "Bản Epic (Unity Mono, x64); đã thử với Assembly-CSharp.dll SHA-256 31128C4F...E877 (có menu gỡ lỗi) và 19DDE25A...E138 (gốc)",
        "tested": "Test log: the patched Assembly-CSharp.dll was verified by re-decompiling (patched SHA-256 31128C4F...E877) and installed. No live play record for the individual debug-menu actions is in the README or the project test log.",
        "tested_vi": "Nhật ký thử: Assembly-CSharp.dll đã vá được kiểm chứng bằng cách dịch ngược lại (SHA-256 sau vá 31128C4F...E877) và đã cài. README và nhật ký thử của dự án không có ghi chép chơi thử từng thao tác của menu gỡ lỗi.",
        "warnings": [
          "The installer replaces Assembly-CSharp.dll; the uninstaller restores your original. The Vietnamese pack does not touch this file, so both work together.",
          "The debug menu is in English only."
        ],
        "warnings_vi": [
          "Trình cài thay Assembly-CSharp.dll; trình gỡ khôi phục tệp gốc của bạn. Bản Việt hóa không đụng tới tệp này nên dùng chung được.",
          "Menu gỡ lỗi chỉ có tiếng Anh."
        ],
        "pack": {
          "version": "v1.0.0",
          "url": "https://github.com/drak905/Drake-Trainer/raw/main/packages/WizardOfLegend-Vietnamese-v1.zip",
          "summary": "BepInEx plugin that adds Tiếng Việt right after English in Options > Language (press Right once from English): 1,948 distinct texts (225 menu / HUD texts, 204 spells, 314 relics, 18 outfits, 192 dialogs, 109 speaker names). No game file is modified, and the Backspace debug menu keeps working (it stays English). Epic build; tested with both the debug-menu and the original Assembly-CSharp.dll. The save never stores Vietnamese: your choice is kept in a BepInEx config file.",
          "summary_vi": "Plugin BepInEx thêm Tiếng Việt ngay sau English trong Options > Language (bấm mũi tên phải một lần từ English): 1.948 đoạn chữ riêng biệt (225 chữ menu / HUD, 204 phép thuật, 314 di vật, 18 trang phục, 192 hội thoại, 109 tên người nói). Không sửa file game nào, và menu gỡ lỗi Backspace vẫn dùng được (vẫn là tiếng Anh). Bản Epic; đã thử với cả Assembly-CSharp.dll có menu gỡ lỗi và bản gốc. Bản lưu không bao giờ ghi tiếng Việt: lựa chọn của bạn nằm trong một tệp cấu hình BepInEx."
        }
      },
      {
        "injection": "Mono Metadata Reflection (ee_resolve.lua)",
        "id": "eastern-exorcist",
        "thumbnail": "assets/thumbnails/eastern-exorcist.jpg",
        "repoFolder": "trainers/17.Eastern-Exorcist",
        "title": "Eastern Exorcist",
        "tags": [
          "Action",
          "2D Soulslike",
          "Unity",
          "Mono Reflection",
          "Cheat Engine"
        ],
        "downloadUrl": "https://github.com/drak905/Drake-Trainer/raw/main/packages/EasternExorcist-Trainer-v1.zip",
        "description": "Mono metadata resolver enumerating CapacityProp and PlayerProperties directly without value scanning.",
        "description_vi": "Bộ phân giải metadata Mono liệt kê trực tiếp CapacityProp và PlayerProperties mà không cần quét giá trị.",
        "version": "v1.0.0",
        "hasTranslation": false,
        "engine": "Unity Mono",
        "features": [
          "Damage Immunity (TakeDamageFactor = 0)",
          "Attack Power Multiplier 10x",
          "Soul Reward Multiplier 10x",
          "2x Movement Speed",
          "Free Level-Ups (Zero EXP)",
          "Free Skill Tree Node Unlocks"
        ],
        "features_vi": [
          "Miễn nhiễm sát thương (TakeDamageFactor = 0)",
          "Hệ số sức tấn công x10",
          "Hệ số điểm linh hồn x10",
          "Tốc độ di chuyển x2",
          "Lên cấp miễn phí (0 EXP)",
          "Mở nút cây kỹ năng miễn phí"
        ],
        "hotkeys": [
          {
            "key": "ee_resolve.lua",
            "effect": "Auto-resolves state, applies multipliers, and builds live cheat table",
            "effect_vi": "Tự phân giải trạng thái, áp hệ số và dựng bảng cheat trực tiếp"
          },
          {
            "key": "TakeDamageFactor",
            "effect": "0 = Immune to all damage",
            "effect_vi": "0 = miễn nhiễm mọi sát thương"
          },
          {
            "key": "AttackFactor",
            "effect": "10x attack damage",
            "effect_vi": "Sát thương tấn công x10"
          },
          {
            "key": "SoulRewardFactor",
            "effect": "10x soul gain",
            "effect_vi": "Điểm linh hồn nhận được x10"
          },
          {
            "key": "MoveSpeedFactor",
            "effect": "2x character movement speed",
            "effect_vi": "Tốc độ di chuyển nhân vật x2"
          },
          {
            "key": "FreeLevelUps",
            "effect": "Level up at zero exp cost",
            "effect_vi": "Lên cấp mà không tốn EXP"
          }
        ],
        "steamUrl": "https://store.steampowered.com/app/1120810",
        "gameBuild": "Unity Mono (Cheat Engine Lua script, no installer)",
        "gameBuild_vi": "Unity Mono (script Lua cho Cheat Engine, không có trình cài)",
        "tested": "README: damage immunity (TakeDamageFactor = 0) was verified in play. Not possible: unlimited jumps (the double-jump limit is enforced by the animation state machine, not a counter). Unresolved: after reaching level 30 HP stayed pinned at exactly 50% of max HP and writes were reverted.",
        "tested_vi": "README: miễn nhiễm sát thương (TakeDamageFactor = 0) đã được kiểm chứng khi chơi. Không làm được: nhảy không giới hạn (giới hạn nhảy đôi do máy trạng thái hoạt ảnh quyết định, không phải một bộ đếm). Chưa giải quyết: sau khi đạt cấp 30, máu bị kẹt đúng ở 50% máu tối đa và các lần ghi đều bị hoàn lại.",
        "warnings": [
          "Needs Cheat Engine. Values are held by a script, so re-run it after any restart.",
          "Single-player use only."
        ],
        "warnings_vi": [
          "Cần Cheat Engine. Giá trị được giữ bằng một script, nên hãy chạy lại sau mỗi lần khởi động lại.",
          "Chỉ dùng khi chơi một mình."
        ],
        "install": [
          "Install Cheat Engine, then start Eastern Exorcist and get into a level.",
          "Download and extract the ZIP. Open Cheat Engine and attach it to EasternExorcist.exe.",
          "Choose File > Execute Script and open ee_resolve.lua. One run resolves every address, applies the loadout and builds the cheat table with freezes.",
          "Edit the settings at the top of ee_resolve.lua (damage, attack, soul reward, move speed factors) before running. Run it again after every restart."
        ],
        "install_vi": [
          "Cài Cheat Engine, rồi mở Eastern Exorcist và vào một màn chơi.",
          "Tải và giải nén tệp ZIP. Mở Cheat Engine và gắn vào EasternExorcist.exe.",
          "Chọn File > Execute Script và mở ee_resolve.lua. Một lần chạy sẽ tìm mọi địa chỉ, áp dụng thiết lập và dựng bảng cheat có đóng băng giá trị.",
          "Sửa các thiết lập ở đầu ee_resolve.lua (hệ số sát thương, tấn công, thưởng linh hồn, tốc độ di chuyển) trước khi chạy. Chạy lại sau mỗi lần khởi động lại."
        ],
        "uninstall": "There is no installer and nothing is copied into the game folder. Uncheck the activation entry (or close Cheat Engine) to stop.",
        "uninstall_vi": "Không có trình cài và không có gì được chép vào thư mục game. Bỏ chọn mục kích hoạt (hoặc đóng Cheat Engine) để dừng."
      },
      {
        "injection": "Static Singleton Root Keeper (Figment.CT)",
        "id": "figment",
        "thumbnail": "assets/thumbnails/figment.jpg",
        "repoFolder": "trainers/18.Figment",
        "title": "Figment",
        "tags": [
          "Action-Adventure",
          "Surreal",
          "Unity",
          "Singleton Keeper",
          "Cheat Engine"
        ],
        "downloadUrl": "https://github.com/drak905/Drake-Trainer/raw/main/packages/Figment-Trainer-v1.zip",
        "description": "Plug-and-play cheat table following PlayerManager and CameraManager singleton roots with a 3000ms scene-keeper.",
        "description_vi": "Bảng cheat cắm là chạy, bám theo gốc singleton của PlayerManager và CameraManager với bộ giữ cảnh 3000ms.",
        "version": "v1.0.0",
        "hasTranslation": false,
        "engine": "Unity Mono",
        "features": [
          "No Damage (isInvulnerable = 1)",
          "Character Movement Speed 2.0x",
          "Camera Zoom-Out Expansion (2.66x)",
          "Scene-Transition Proof Auto-Keeper"
        ],
        "features_vi": [
          "Không nhận sát thương (isInvulnerable = 1)",
          "Tốc độ di chuyển nhân vật 2,0x",
          "Mở rộng thu nhỏ camera (2,66x)",
          "Tự giữ khi chuyển cảnh"
        ],
        "hotkeys": [
          {
            "key": "Trainer Activate",
            "key_vi": "Kích hoạt trainer",
            "effect": "Automatically attaches and tracks singleton roots",
            "effect_vi": "Tự động gắn vào và theo dõi gốc singleton"
          },
          {
            "key": "No Damage",
            "key_vi": "Không nhận sát thương",
            "effect": "Enabled (invulnerable to all enemy damage)",
            "effect_vi": "Bật (miễn nhiễm mọi sát thương từ kẻ địch)"
          },
          {
            "key": "Character Speed",
            "key_vi": "Tốc độ nhân vật",
            "effect": "2.0x walking/running speed",
            "effect_vi": "Tốc độ đi/chạy 2,0x"
          },
          {
            "key": "Camera Zoom-Out",
            "key_vi": "Thu nhỏ camera",
            "effect": "Widens field of view",
            "effect_vi": "Mở rộng tầm nhìn"
          }
        ],
        "steamUrl": "https://store.steampowered.com/app/493540",
        "gameBuild": "Unity Mono (Cheat Engine table, no installer)",
        "gameBuild_vi": "Unity Mono (bảng Cheat Engine, không có trình cài)",
        "tested": "No test result is recorded in the README or the project test log for this table. The README describes the 3000 ms keeper that re-applies the settings after scene changes (it can take up to three seconds).",
        "tested_vi": "README và nhật ký thử của dự án không ghi kết quả kiểm thử cho bảng này. README mô tả bộ giữ giá trị chạy mỗi 3000 ms để áp dụng lại thiết lập sau khi đổi cảnh (có thể mất tới ba giây).",
        "warnings": [
          "Needs Cheat Engine. In Cheat Engine open Settings > Extra and disable \"Query memory region routines\".",
          "Attach to the game before activating the table, and deactivate it before switching to another process.",
          "Single-player use only."
        ],
        "warnings_vi": [
          "Cần Cheat Engine. Trong Cheat Engine mở Settings > Extra và tắt \"Query memory region routines\".",
          "Hãy gắn vào game trước khi kích hoạt bảng, và tắt bảng trước khi chuyển sang tiến trình khác.",
          "Chỉ dùng khi chơi một mình."
        ],
        "install": [
          "Install Cheat Engine, then start Figment and enter a level.",
          "Download and extract the ZIP. Open Cheat Engine and attach it to Figment.exe.",
          "Load Figment.CT (File > Load).",
          "Tick \"Figment Trainer - Activate\". Three child entries appear: Camera Zoom-Out Addition, Character Speed Multiplier and No Damage."
        ],
        "install_vi": [
          "Cài Cheat Engine, rồi mở Figment và vào một màn chơi.",
          "Tải và giải nén tệp ZIP. Mở Cheat Engine và gắn vào Figment.exe.",
          "Nạp Figment.CT (File > Load).",
          "Đánh dấu \"Figment Trainer - Activate\". Ba mục con sẽ hiện: Camera Zoom-Out Addition, Character Speed Multiplier và No Damage."
        ],
        "uninstall": "There is no installer and nothing is copied into the game folder. Uncheck the activation entry (or close Cheat Engine) to stop.",
        "uninstall_vi": "Không có trình cài và không có gì được chép vào thư mục game. Bỏ chọn mục kích hoạt (hoặc đóng Cheat Engine) để dừng."
      },
      {
        "injection": "Mono Metadata Hook + Root-Motion Animator (f2_resolve.lua)",
        "id": "figment-2-creed-valley",
        "thumbnail": "assets/thumbnails/figment-2-creed-valley.jpg",
        "repoFolder": "trainers/19.Figment-2-Creed-Valley",
        "title": "Figment 2: Creed Valley",
        "tags": [
          "Action-Adventure",
          "Musical",
          "Unity",
          "Animator Hook",
          "Cheat Engine"
        ],
        "downloadUrl": "https://github.com/drak905/Drake-Trainer/raw/main/packages/Figment2-Trainer-v1.zip",
        "description": "Custom resolver traversing non-standard 'Figment' assembly definitions, scaling root-motion Animator.speed.",
        "description_vi": "Bộ phân giải tùy chỉnh duyệt các định nghĩa assembly 'Figment' không chuẩn và nhân tốc độ Animator.speed của root-motion.",
        "version": "v1.0.0",
        "hasTranslation": false,
        "engine": "Unity Mono (Figment Assembly)",
        "features": [
          "God Mode (isInvulnerable = 1)",
          "Animation & Run Speed 3.0x",
          "Max Health Expansion",
          "Instant Shard Collector",
          "Camera Zoom-Out Addition",
          "Emergency Stop Script (f2_stop.lua)"
        ],
        "features_vi": [
          "Bất tử (isInvulnerable = 1)",
          "Tốc độ hoạt ảnh và chạy 3,0x",
          "Mở rộng máu tối đa",
          "Thu thập mảnh ngay lập tức",
          "Thêm thu nhỏ camera",
          "Script dừng khẩn cấp (f2_stop.lua)"
        ],
        "hotkeys": [
          {
            "key": "f2_resolve.lua",
            "effect": "Executes full resolver and applies settings",
            "effect_vi": "Chạy bộ phân giải đầy đủ và áp dụng cài đặt"
          },
          {
            "key": "Invulnerable",
            "key_vi": "Bất tử",
            "effect": "True (freeze isInvulnerable = 1)",
            "effect_vi": "Đúng (khóa isInvulnerable = 1)"
          },
          {
            "key": "Anim Speed",
            "key_vi": "Tốc độ hoạt ảnh",
            "effect": "3.0x (tunes movement and combat animation rate)",
            "effect_vi": "3,0x (tinh chỉnh tốc độ hoạt ảnh di chuyển và chiến đấu)"
          },
          {
            "key": "Camera Zoom",
            "key_vi": "Zoom camera",
            "effect": "5.0 (expands orthographic view)",
            "effect_vi": "5,0 (mở rộng góc nhìn orthographic)"
          },
          {
            "key": "f2_stop.lua",
            "effect": "Emergency stop / restore stock values",
            "effect_vi": "Dừng khẩn cấp / khôi phục giá trị gốc"
          }
        ],
        "steamUrl": "https://store.steampowered.com/app/1085220",
        "gameBuild": "Unity Mono, game code in the \"Figment\" assembly (Cheat Engine Lua script, no installer)",
        "gameBuild_vi": "Unity Mono, mã game nằm trong assembly \"Figment\" (script Lua cho Cheat Engine, không có trình cài)",
        "tested": "No test result is recorded in the README or the project test log for this script. The README notes that raising Animator.speed is the only lever that changed movement speed, and that 2.0 is barely noticeable while 3.0 is clear.",
        "tested_vi": "README và nhật ký thử của dự án không ghi kết quả kiểm thử cho script này. README ghi rằng chỉnh Animator.speed là cách duy nhất làm đổi tốc độ di chuyển, và 2,0 gần như không thấy rõ còn 3,0 thì rõ.",
        "warnings": [
          "Needs Cheat Engine. The game exe is \"Figment 2.exe\" (with a space).",
          "Run the script again after a restart or a scene change. If Cheat Engine becomes sluggish, run f2_stop.lua (emergency stop).",
          "Single-player use only."
        ],
        "warnings_vi": [
          "Cần Cheat Engine. Tệp chạy của game là \"Figment 2.exe\" (có dấu cách).",
          "Hãy chạy lại script sau khi khởi động lại hoặc đổi cảnh. Nếu Cheat Engine bị chậm, hãy chạy f2_stop.lua (dừng khẩn cấp).",
          "Chỉ dùng khi chơi một mình."
        ],
        "install": [
          "Install Cheat Engine, then start Figment 2 and get into a level.",
          "Download and extract the ZIP. Open Cheat Engine and attach it to \"Figment 2.exe\".",
          "Choose File > Execute Script and open f2_resolve.lua. One run resolves everything and applies the settings at the top of the script.",
          "Figment2.CT is only for manual tuning; the script does not need it."
        ],
        "install_vi": [
          "Cài Cheat Engine, rồi mở Figment 2 và vào một màn chơi.",
          "Tải và giải nén tệp ZIP. Mở Cheat Engine và gắn vào \"Figment 2.exe\".",
          "Chọn File > Execute Script và mở f2_resolve.lua. Một lần chạy sẽ tìm mọi thứ và áp dụng các thiết lập ở đầu script.",
          "Figment2.CT chỉ để chỉnh tay; script không cần tới nó."
        ],
        "uninstall": "Run f2_stop.lua (stops the keeper and unfreezes everything). Nothing is copied into the game folder.",
        "uninstall_vi": "Chạy f2_stop.lua (dừng bộ giữ giá trị và bỏ đóng băng mọi thứ). Không có gì được chép vào thư mục game."
      },
      {
        "injection": "PlayerHealthBar._pawn Reflection (jotun_resolve.lua)",
        "id": "jotun-valhalla-edition",
        "thumbnail": "assets/thumbnails/jotun-valhalla-edition.jpg",
        "repoFolder": "trainers/20.Jotun-Valhalla-Edition",
        "title": "Jotun: Valhalla Edition",
        "tags": [
          "Action",
          "Mythology",
          "Unity",
          "Pawn Reflection",
          "Cheat Engine"
        ],
        "downloadUrl": "https://github.com/drak905/Drake-Trainer/raw/main/packages/Jotun-Trainer-v1.zip",
        "description": "Direct reflection through PlayerHealthBar._pawn, giving unlimited god power charges and 10x attack multipliers.",
        "description_vi": "Reflection trực tiếp qua PlayerHealthBar._pawn, cho vô hạn lượt sức mạnh thần và hệ số tấn công x10.",
        "version": "v1.0.0",
        "hasTranslation": false,
        "engine": "Unity Mono",
        "features": [
          "God Power Charges 99 (Never Deplete)",
          "Move Speed Multiplier 4.0x",
          "Normal Attack Damage 100 (10x stock)",
          "Charged Attack Damage 100",
          "Invulnerability Freeze"
        ],
        "features_vi": [
          "Sức mạnh thần 99 lượt (không bao giờ cạn)",
          "Hệ số tốc độ di chuyển 4,0x",
          "Sát thương đòn thường 100 (gấp 10 lần gốc)",
          "Sát thương đòn tụ lực 100",
          "Khóa bất tử"
        ],
        "hotkeys": [
          {
            "key": "jotun_resolve.lua",
            "effect": "Single-run full pawn resolution",
            "effect_vi": "Phân giải pawn đầy đủ trong một lần chạy"
          },
          {
            "key": "God Powers",
            "key_vi": "Sức mạnh thần",
            "effect": "99 charges (Thor, Freya, Heimdall, etc. never deplete)",
            "effect_vi": "99 lượt (Thor, Freya, Heimdall... không bao giờ cạn)"
          },
          {
            "key": "Speed Multiplier",
            "key_vi": "Hệ số tốc độ",
            "effect": "4.0x sprint/run speed",
            "effect_vi": "Tốc độ chạy nước rút/chạy 4,0x"
          },
          {
            "key": "Normal Attack",
            "key_vi": "Đòn thường",
            "effect": "100 damage (was 10)",
            "effect_vi": "100 sát thương (gốc là 10)"
          },
          {
            "key": "Charged Attack",
            "key_vi": "Đòn tụ lực",
            "effect": "100 damage (was 55)",
            "effect_vi": "100 sát thương (gốc là 55)"
          }
        ],
        "steamUrl": "https://store.steampowered.com/app/323580",
        "gameBuild": "Unity Mono (Cheat Engine Lua script, no installer)",
        "gameBuild_vi": "Unity Mono (script Lua cho Cheat Engine, không có trình cài)",
        "tested": "No test result is recorded in the README or the project test log for this script.",
        "tested_vi": "README và nhật ký thử của dự án không ghi kết quả kiểm thử cho script này.",
        "warnings": [
          "Needs Cheat Engine. The cheat table holds heap addresses that go stale between sessions, so run the script again after any restart.",
          "Single-player use only."
        ],
        "warnings_vi": [
          "Cần Cheat Engine. Bảng cheat giữ địa chỉ vùng nhớ sẽ hết hiệu lực giữa các phiên, nên hãy chạy lại script sau mỗi lần khởi động lại.",
          "Chỉ dùng khi chơi một mình."
        ],
        "install": [
          "Install Cheat Engine, then start Jotun and get in-game.",
          "Download and extract the ZIP. Open Cheat Engine and attach it to Jotun.exe.",
          "Choose File > Execute Script and open jotun_resolve.lua. One run resolves every address and applies the whole setup.",
          "Jotun.CT can also be loaded for the table entries, but the script is the part that lasts."
        ],
        "install_vi": [
          "Cài Cheat Engine, rồi mở Jotun và vào game.",
          "Tải và giải nén tệp ZIP. Mở Cheat Engine và gắn vào Jotun.exe.",
          "Chọn File > Execute Script và mở jotun_resolve.lua. Một lần chạy sẽ tìm mọi địa chỉ và áp dụng toàn bộ thiết lập.",
          "Cũng có thể nạp Jotun.CT để lấy các mục bảng, nhưng phần bền vững là script."
        ],
        "uninstall": "There is no installer and nothing is copied into the game folder. Uncheck the activation entry (or close Cheat Engine) to stop.",
        "uninstall_vi": "Không có trình cài và không có gì được chép vào thư mục game. Bỏ chọn mục kích hoạt (hoặc đóng Cheat Engine) để dừng."
      },
      {
        "injection": "Guarded VTable Health-Write Hook (Redacted.CT)",
        "id": "redacted",
        "thumbnail": "assets/thumbnails/redacted.jpg",
        "repoFolder": "trainers/21.Redacted",
        "title": "[REDACTED]",
        "tags": [
          "Roguelike",
          "Action",
          "Unreal Engine",
          "VTable Hook",
          "Cheat Engine"
        ],
        "downloadUrl": "https://github.com/drak905/Drake-Trainer/raw/main/packages/Redacted-Trainer-v1.zip",
        "description": "Unreal Engine 4 shipping binary hook blocking player health decrements with player-vtable validation.",
        "description_vi": "Hook file thực thi shipping của Unreal Engine 4 chặn việc giảm máu của người chơi, có kiểm tra vtable của người chơi.",
        "version": "v1.2.1",
        "hasTranslation": false,
        "engine": "Unreal Engine 4 (64-bit)",
        "features": [
          "No Damage (Player-VTable Guarded)",
          "100x Collected Item Multiplier",
          "Currency Wallet Resolver (Tracks 7 In-Game Currencies)"
        ],
        "features_vi": [
          "Không nhận sát thương (bảo vệ vtable người chơi)",
          "Hệ số vật phẩm thu thập x100",
          "Bộ phân giải ví tiền tệ (theo dõi 7 loại tiền trong game)"
        ],
        "hotkeys": [
          {
            "key": "Trainer Activate",
            "key_vi": "Kích hoạt trainer",
            "effect": "Attaches to Redacted-Win64-Shipping.exe",
            "effect_vi": "Gắn vào Redacted-Win64-Shipping.exe"
          },
          {
            "key": "No Damage",
            "key_vi": "Không nhận sát thương",
            "effect": "Enabled (Blocks damage, healing functions normally)",
            "effect_vi": "Bật (chặn sát thương, hồi máu vẫn bình thường)"
          },
          {
            "key": "Collected Items",
            "key_vi": "Vật phẩm thu thập",
            "effect": "100x multiplier on progression rewards",
            "effect_vi": "Hệ số x100 cho phần thưởng tiến trình"
          },
          {
            "key": "Wallet Resolver",
            "key_vi": "Bộ phân giải ví",
            "effect": "Monitors active currency balances",
            "effect_vi": "Theo dõi số dư các loại tiền đang dùng"
          }
        ],
        "steamUrl": "https://store.steampowered.com/app/2229940",
        "gameBuild": "Unreal Engine 4, Redacted-Win64-Shipping.exe; table 1.3.0-dev1 (1.2.1 is the last fully gameplay-verified release)",
        "gameBuild_vi": "Unreal Engine 4, Redacted-Win64-Shipping.exe; bảng 1.3.0-dev1 (1.2.1 là bản cuối được kiểm chứng đầy đủ khi chơi)",
        "tested": "README: version 1.2.1 is the last fully gameplay-verified release; the table is now 1.3.0-dev1. No Damage and the 100x collected-item multiplier are verified hooks. One-Hit Kill is experimental and off by default, because the broad filter was found to block room progression. The currency group is read-only and still in development; the multiplier does not multiply the spendable wallet balance.",
        "tested_vi": "README: bản 1.2.1 là bản cuối cùng được kiểm chứng đầy đủ khi chơi; bảng hiện là 1.3.0-dev1. No Damage và hệ số nhân vật phẩm thu thập x100 là các hook đã kiểm chứng. Hạ gục một đòn là thử nghiệm và mặc định tắt vì bộ lọc rộng đã làm chặn việc qua phòng. Nhóm tiền tệ chỉ đọc và vẫn đang phát triển; hệ số nhân không nhân số dư ví có thể tiêu.",
        "warnings": [
          "Needs Cheat Engine. Attach to Redacted-Win64-Shipping.exe, not to the small Redacted.exe launcher.",
          "Repeat the steps every time the game or Cheat Engine restarts: process IDs and addresses are not stored in the table.",
          "A game update may change module offsets for this verified build."
        ],
        "warnings_vi": [
          "Cần Cheat Engine. Hãy gắn vào Redacted-Win64-Shipping.exe, không gắn vào Redacted.exe nhỏ (trình khởi chạy).",
          "Lặp lại các bước mỗi khi game hoặc Cheat Engine khởi động lại: ID tiến trình và địa chỉ không được lưu trong bảng.",
          "Bản cập nhật game có thể làm đổi các offset module của bản đã kiểm chứng này."
        ],
        "install": [
          "Install Cheat Engine, start REDACTED and enter the playable game world.",
          "Download and extract the ZIP. Open Cheat Engine and attach it to Redacted-Win64-Shipping.exe (not Redacted.exe).",
          "Load Redacted.CT and tick \"REDACTED Trainer - Activate\".",
          "Leave No Damage Enabled, One-Hit Kill Disabled and Collected Item Multiplier at 100."
        ],
        "install_vi": [
          "Cài Cheat Engine, mở REDACTED và vào thế giới chơi được.",
          "Tải và giải nén tệp ZIP. Mở Cheat Engine và gắn vào Redacted-Win64-Shipping.exe (không phải Redacted.exe).",
          "Nạp Redacted.CT và đánh dấu \"REDACTED Trainer - Activate\".",
          "Để No Damage là Enabled, One-Hit Kill là Disabled và Collected Item Multiplier là 100."
        ],
        "uninstall": "There is no installer and nothing is copied into the game folder. Uncheck the activation entry (or close Cheat Engine) to stop.",
        "uninstall_vi": "Không có trình cài và không có gì được chép vào thư mục game. Bỏ chọn mục kích hoạt (hoặc đóng Cheat Engine) để dừng."
      },
      {
        "injection": "Persistent Mono Root Keeper (RiverCityGirls.CT)",
        "id": "river-city-girls",
        "thumbnail": "assets/thumbnails/river-city-girls.jpg",
        "repoFolder": "trainers/22.River-City-Girls",
        "title": "River City Girls",
        "tags": [
          "Beat 'em up",
          "Action",
          "Unity",
          "Singleton Keeper",
          "Cheat Engine"
        ],
        "downloadUrl": "https://github.com/drak905/Drake-Trainer/raw/main/packages/RiverCityGirls-Trainer-v1.zip",
        "description": "Tracks PlayerManager.s_instance and PlayerAttributes with persistent scene hooks and stat caps.",
        "description_vi": "Theo dõi PlayerManager.s_instance và PlayerAttributes bằng hook cảnh bền vững và giới hạn chỉ số.",
        "version": "v1.0.0",
        "hasTranslation": false,
        "engine": "Unity Mono",
        "features": [
          "No Damage (Invincibility Lock)",
          "One-Hit Kill (100,000x Damage Multiplier)",
          "Money & XP Multiplier 10x",
          "Movement Speed 2.0x",
          "Max All Character Stats (Caps Stamina, Special, Agility, Weapons, Attack, Luck)"
        ],
        "features_vi": [
          "Không nhận sát thương (khóa vô địch)",
          "Hạ gục một đòn (hệ số sát thương 100.000x)",
          "Hệ số tiền và XP x10",
          "Tốc độ di chuyển 2,0x",
          "Tối đa mọi chỉ số nhân vật (Thể lực, Đặc biệt, Nhanh nhẹn, Vũ khí, Tấn công, May mắn)"
        ],
        "hotkeys": [
          {
            "key": "Trainer Activate",
            "key_vi": "Kích hoạt trainer",
            "effect": "Initializes hooks & 3000ms keeper",
            "effect_vi": "Khởi tạo hook và bộ giữ 3000ms"
          },
          {
            "key": "No Damage",
            "key_vi": "Không nhận sát thương",
            "effect": "Enabled (Uses debug-invincibility + player invincibility)",
            "effect_vi": "Bật (dùng debug-invincibility và player invincibility)"
          },
          {
            "key": "One-Hit Kill",
            "key_vi": "Hạ gục một đòn",
            "effect": "Enabled (100,000x player & weapon damage)",
            "effect_vi": "Bật (sát thương người chơi và vũ khí 100.000x)"
          },
          {
            "key": "Money + XP Multiplier",
            "key_vi": "Tiền + XP",
            "effect": "10x gain multiplier",
            "effect_vi": "Hệ số nhận tiền và XP x10"
          },
          {
            "key": "Character Speed",
            "key_vi": "Tốc độ nhân vật",
            "effect": "2.0x walk/run speed",
            "effect_vi": "Tốc độ đi/chạy 2,0x"
          },
          {
            "key": "Max All Stats",
            "key_vi": "Tối đa mọi chỉ số",
            "effect": "Caps all 4 character profile attributes",
            "effect_vi": "Tối đa cả 4 thuộc tính hồ sơ nhân vật"
          }
        ],
        "steamUrl": "https://store.steampowered.com/app/1049320",
        "gameBuild": "64-bit Unity Mono build of RiverCityGirls.exe (Cheat Engine table, no installer)",
        "gameBuild_vi": "Bản Unity Mono 64-bit của RiverCityGirls.exe (bảng Cheat Engine, không có trình cài)",
        "tested": "No test result is recorded in the README or the project test log for this table. The README describes that it resolves classes and methods each time it is activated and restores the original method bytes when unchecked.",
        "tested_vi": "README và nhật ký thử của dự án không ghi kết quả kiểm thử cho bảng này. README mô tả rằng bảng tìm lại lớp và phương thức mỗi lần kích hoạt và khôi phục byte phương thức gốc khi bỏ chọn.",
        "warnings": [
          "Needs Cheat Engine. The same table can be reused after restarting the game and Cheat Engine.",
          "Ordinary inventory items are deliberately not duplicated (the game keeps them in a small slot list)."
        ],
        "warnings_vi": [
          "Cần Cheat Engine. Có thể dùng lại cùng một bảng sau khi khởi động lại game và Cheat Engine.",
          "Vật phẩm trong túi thường cố ý không được nhân bản (game giữ chúng trong một danh sách ô nhỏ)."
        ],
        "install": [
          "Install Cheat Engine, then start River City Girls and enter the game world.",
          "Download and extract the ZIP. Open Cheat Engine and attach it to RiverCityGirls.exe.",
          "Load RiverCityGirls.CT and tick \"River City Girls Trainer - Activate\"."
        ],
        "install_vi": [
          "Cài Cheat Engine, rồi mở River City Girls và vào thế giới game.",
          "Tải và giải nén tệp ZIP. Mở Cheat Engine và gắn vào RiverCityGirls.exe.",
          "Nạp RiverCityGirls.CT và đánh dấu \"River City Girls Trainer - Activate\"."
        ],
        "uninstall": "Untick the activation entry: it stops the timer, restores the original method bytes and the character-stat bonuses. Nothing is copied into the game folder.",
        "uninstall_vi": "Bỏ chọn mục kích hoạt: nó dừng bộ đếm giờ, khôi phục byte phương thức gốc và các chỉ số nhân vật. Không có gì được chép vào thư mục game."
      },
      {
        "injection": "Static Module-Anchored Pointer Path (ScourgeBringer.CT)",
        "id": "scourgebringer",
        "thumbnail": "assets/thumbnails/scourgebringer.jpg",
        "repoFolder": "trainers/23.ScourgeBringer",
        "title": "ScourgeBringer",
        "tags": [
          "Roguelite",
          "Platformer",
          "Native AOT",
          "Pointer Path",
          "Cheat Engine",
          "Has Translation"
        ],
        "downloadUrl": "https://github.com/drak905/Drake-Trainer/raw/main/packages/ScourgeBringer-Trainer-v1.zip",
        "description": "Direct module pointer path [[ScourgeBringer.exe+1F57F98]+8] anchored to player object; zero scripts needed.",
        "description_vi": "Đường dẫn con trỏ module trực tiếp [[ScourgeBringer.exe+1F57F98]+8] neo vào đối tượng người chơi, không cần script.",
        "version": "v1.0.0",
        "hasTranslation": true,
        "translationName": "Vietnamese v1.0.0",
        "engine": "Native AOT (64-bit)",
        "features": [
          "Infinite HP / Max HP Lock",
          "Infinite Blood Shards",
          "Infinite Skill Points",
          "Unlimited Buff Stacks (Reload +500%, Sword Damage +500%, Gun Damage +500%, Critical Rate +500%)"
        ],
        "features_vi": [
          "Khóa HP / HP tối đa vô hạn",
          "Mảnh máu vô hạn",
          "Điểm kỹ năng vô hạn",
          "Chồng buff không giới hạn (Nạp đạn +500%, Sát thương kiếm +500%, Sát thương súng +500%, Tỉ lệ chí mạng +500%)"
        ],
        "hotkeys": [
          {
            "key": "Load Table",
            "key_vi": "Nạp bảng",
            "effect": "Instant resolution on table load",
            "effect_vi": "Phân giải ngay khi nạp bảng"
          },
          {
            "key": "HP / Max HP",
            "key_vi": "HP / HP tối đa",
            "effect": "Freeze at desired health",
            "effect_vi": "Đóng băng ở mức máu mong muốn"
          },
          {
            "key": "Blood Shards",
            "key_vi": "Mảnh máu",
            "effect": "Set custom currency quantity",
            "effect_vi": "Đặt số lượng tiền tệ tùy ý"
          },
          {
            "key": "Skill Points",
            "key_vi": "Điểm kỹ năng",
            "effect": "Unlocks all tree progression",
            "effect_vi": "Mở khóa toàn bộ tiến trình cây kỹ năng"
          },
          {
            "key": "Buff Stacks",
            "key_vi": "Chồng buff",
            "effect": "Uncapped stack injection (+5% per stack)",
            "effect_vi": "Chèn chồng buff không giới hạn (+5% mỗi chồng)"
          }
        ],
        "steamUrl": "https://store.steampowered.com/app/1037020",
        "gameBuild": "Native AOT build of ScourgeBringer.exe (Cheat Engine table, no installer)",
        "gameBuild_vi": "Bản Native AOT của ScourgeBringer.exe (bảng Cheat Engine, không có trình cài)",
        "tested": "README: the pointer path was verified across a restart (different process ID and heap addresses, same correct values). Buff stacks have no observed cap. Skill points persist between runs; buffs reset every run.",
        "tested_vi": "README: đường dẫn con trỏ đã được kiểm chứng qua một lần khởi động lại (ID tiến trình và địa chỉ vùng nhớ khác, nhưng giá trị vẫn đúng). Số lớp buff chưa thấy giới hạn. Điểm kỹ năng được giữ giữa các ván; buff đặt lại mỗi ván.",
        "warnings": [
          "Needs Cheat Engine. Values change the live player object only; HP resets to the new run's values when a run starts.",
          "Skill points are meta-progression and persist."
        ],
        "warnings_vi": [
          "Cần Cheat Engine. Giá trị chỉ đổi đối tượng người chơi đang chạy; máu đặt lại theo ván mới khi bắt đầu ván.",
          "Điểm kỹ năng là tiến trình meta và được giữ lại."
        ],
        "install": [
          "Install Cheat Engine, then start ScourgeBringer.",
          "Download and extract the ZIP. Open Cheat Engine and attach it to ScourgeBringer.exe.",
          "Choose File > Load and open ScourgeBringer.CT. Every value resolves at once: no scanning, no script."
        ],
        "install_vi": [
          "Cài Cheat Engine, rồi mở ScourgeBringer.",
          "Tải và giải nén tệp ZIP. Mở Cheat Engine và gắn vào ScourgeBringer.exe.",
          "Chọn File > Load và mở ScourgeBringer.CT. Mọi giá trị được tìm ngay: không cần quét, không cần script."
        ],
        "uninstall": "Nothing is installed: close Cheat Engine. Nothing is copied into the game folder.",
        "uninstall_vi": "Không có gì được cài: chỉ cần đóng Cheat Engine. Không có gì được chép vào thư mục game.",
        "pack": {
          "version": "v1.0.0",
          "url": "https://github.com/drak905/Drake-Trainer/raw/main/packages/ScourgeBringer-Vietnamese-v1.zip",
          "summary": "Replaces the game's Italian language slot with Tiếng Việt: all 1,268 text entries plus 23 baked UI labels in common_2.xnb (crisp custom Vietnamese pixel font strictly fitted to each vanilla sprite box), 9 controls-diagram labels in common_3.xnb (pixel BẮN) and 11 F1 feedback-overlay labels in feedback.xnb; settings.ini is switched to the HD font. No exe, DLL or save is edited; Uninstall.bat restores the originals from .VANILLA backups. Earlier live captures confirmed catalog text in Settings (Ngôn ngữ = Tiếng Việt), while the old GDI menu build clipped labels; the pixel-font fix passed 51/51 pack tests and 11/11 installer tests offline and awaits fresh live capture after Epic OAuth permission is approved. The translation is machine-assisted and has not been read by a native speaker.",
          "summary_vi": "Gói Việt hóa thay ô ngôn ngữ Ý bằng Tiếng Việt: toàn bộ 1.268 mục chữ, cùng 23 nhãn giao diện vẽ sẵn trong common_2.xnb (font pixel tiếng Việt riêng khớp tuyệt đối từng khung sprite gốc), 9 nhãn sơ đồ điều khiển trong common_3.xnb (BẮN dùng font pixel) và 11 nhãn lớp phản hồi F1 trong feedback.xnb; settings.ini được chuyển sang font nét cao. Không sửa exe, DLL hay tệp lưu; Uninstall.bat khôi phục bản gốc từ bản sao lưu .VANILLA. Ảnh chụp trực tiếp bản GDI cũ xác nhận chữ catalog trong Cài đặt hiển thị tốt nhưng phát hiện cắt chữ ở menu; bản sửa font pixel đã pass 51/51 test gói và 11/11 test trình cài, chờ chụp lại trực tiếp sau khi cấp quyền Epic OAuth. Bản dịch có hỗ trợ máy, chưa có người Việt bản ngữ đọc lại."
        }
      },
      {
        "injection": "Chrome DevTools Protocol (CDP) WebSocket Injector",
        "id": "sol-cesto",
        "thumbnail": "assets/thumbnails/sol-cesto.jpg",
        "repoFolder": "trainers/24.Sol-Cesto",
        "title": "Sol Cesto",
        "tags": [
          "Roguelike",
          "Dungeon Crawler",
          "Construct 3",
          "WebView2",
          "CDP Python"
        ],
        "downloadUrl": "https://github.com/drak905/Drake-Trainer/raw/main/packages/SolCesto-Trainer-v1.zip",
        "description": "Direct WebSocket CDP bridge connecting to msedgewebview2.exe Web Worker runtime (workermain.js).",
        "description_vi": "Cầu nối WebSocket CDP trực tiếp tới runtime Web Worker (workermain.js) của msedgewebview2.exe.",
        "version": "v1.0.0",
        "hasTranslation": false,
        "engine": "Construct 3 (HTML5 / WebView2)",
        "features": [
          "Dual Launcher (PlaySolCesto.bat / StartTrainer.bat)",
          "God Mode (Infinite Lives & Shields)",
          "Infinite Gold & Keys",
          "Instant Room Clear",
          "Unlock All Character Stars & Perks",
          "Real-Time CDP Worker Memory Injection"
        ],
        "features_vi": [
          "Hai trình khởi chạy (PlaySolCesto.bat / StartTrainer.bat)",
          "Bất tử (mạng và khiên vô hạn)",
          "Vàng và chìa khóa vô hạn",
          "Dọn phòng tức thì",
          "Mở khóa mọi sao và đặc quyền nhân vật",
          "Chèn bộ nhớ Worker CDP theo thời gian thực"
        ],
        "hotkeys": [
          {
            "key": "PlaySolCesto.bat",
            "effect": "Launches game with remote debugging & starts trainer",
            "effect_vi": "Chạy game với chế độ gỡ lỗi từ xa và khởi động trainer"
          },
          {
            "key": "StartTrainer.bat",
            "effect": "Attaches to already-running game on port 9222",
            "effect_vi": "Gắn vào game đang chạy qua cổng 9222"
          },
          {
            "key": "God Mode",
            "key_vi": "Bất tử",
            "effect": "Infinite health & shield recharge",
            "effect_vi": "Máu và khiên hồi vô hạn"
          },
          {
            "key": "Currencies",
            "key_vi": "Tiền tệ",
            "effect": "Max gold, keys, stars",
            "effect_vi": "Vàng, chìa khóa và sao ở mức tối đa"
          },
          {
            "key": "Auto-Clear",
            "key_vi": "Tự động dọn phòng",
            "effect": "Instant room win",
            "effect_vi": "Thắng phòng ngay lập tức"
          }
        ],
        "store": "Epic Games",
        "steamUrl": "https://store.steampowered.com/app/2738490",
        "gameBuild": "Construct 3 game in a WebView2 shell (SolCesto.exe); Epic Online Services DLL present",
        "gameBuild_vi": "Game Construct 3 trong vỏ WebView2 (SolCesto.exe); có DLL Epic Online Services",
        "tested": "README: the trainer works through the Chrome DevTools Protocol, because Cheat Engine finds nothing useful in SolCesto.exe. It re-asserts your loadout every second. The README says all 85 meta-progression unlocks (star upgrades, 7 characters, 10 talents) are already written into the game's own save.",
        "tested_vi": "README: trainer hoạt động qua Chrome DevTools Protocol vì Cheat Engine không tìm được gì hữu ích trong SolCesto.exe. Nó áp dụng lại thiết lập của bạn mỗi giây. README ghi rằng cả 85 mục mở khóa meta (nâng cấp sao, 7 nhân vật, 10 thiên phú) đã được ghi sẵn vào bản lưu của game.",
        "warnings": [
          "Needs Python 3.10 or newer (no pip packages). Leave the console window open while you play: closing it stops the trainer.",
          "PlaySolCesto.bat starts the game with a debug port (9222) for that launch only. If the game already runs with the port open, use StartTrainer.bat.",
          "The README says not to write the \"actions\" variable: it never fires the door check and can wipe real progress."
        ],
        "warnings_vi": [
          "Cần Python 3.10 trở lên (không cần gói pip). Hãy để cửa sổ console mở khi chơi: đóng nó là trainer dừng.",
          "PlaySolCesto.bat mở game với một cổng gỡ lỗi (9222) chỉ cho lần chạy đó. Nếu game đang chạy sẵn với cổng đã mở, hãy dùng StartTrainer.bat.",
          "README dặn không ghi biến \"actions\": nó không kích hoạt kiểm tra cửa và có thể xóa tiến trình thật."
        ],
        "install": [
          "Install Python 3.10 or newer. Download and extract the ZIP anywhere.",
          "Double-click PlaySolCesto.bat. It starts the game with the debug port, waits for it, then runs the trainer.",
          "Leave the console window open while you play. If the game is already running with the port open, use StartTrainer.bat instead.",
          "Edit the loadout at the top of solcesto_trainer.py if you want other values."
        ],
        "install_vi": [
          "Cài Python 3.10 trở lên. Tải và giải nén tệp ZIP ở bất kỳ đâu.",
          "Nhấp đúp PlaySolCesto.bat. Nó mở game cùng cổng gỡ lỗi, chờ cổng sẵn sàng rồi chạy trainer.",
          "Để cửa sổ console mở trong khi chơi. Nếu game đã chạy sẵn với cổng mở, hãy dùng StartTrainer.bat.",
          "Sửa thiết lập ở đầu solcesto_trainer.py nếu muốn giá trị khác."
        ],
        "uninstall": "Close the console window: the trainer stops. No game file is changed. meta_backup.json is a safety copy of the meta-progression save arrays.",
        "uninstall_vi": "Đóng cửa sổ console: trainer dừng. Không tệp game nào bị đổi. meta_backup.json là bản sao an toàn của các mảng lưu tiến trình meta."
      },
      {
        "injection": "BepInEx 5.4.23 + HarmonyX (winhttp.dll)",
        "id": "speedbrawl",
        "thumbnail": "assets/thumbnails/speedbrawl.jpg",
        "repoFolder": "trainers/25.SpeedBrawl",
        "title": "SpeedBrawl",
        "tags": [
          "Beat 'em up",
          "Racing-Combat",
          "Unity",
          "BepInEx",
          "In-Game Menu"
        ],
        "downloadUrl": "https://github.com/drak905/Drake-Trainer/releases/download/v1.0.0/SpeedBrawl-Trainer-v1.zip",
        "description": "Comprehensive BepInEx & HarmonyX in-game overlay trainer with God Mode, unlimited jumps, stamina lock, infinite coins & items, and full-screen item ESP.",
        "description_vi": "Trainer overlay toàn diện dùng BepInEx và HarmonyX: bất tử, nhảy không giới hạn, khóa thể lực, xu và vật phẩm vô hạn, cùng ESP vật phẩm toàn màn hình.",
        "version": "v1.0.0",
        "hasTranslation": false,
        "engine": "Unity 2019 Mono",
        "features": [
          "In-Game Overlay Menu (Insert, Mouse-Operable)",
          "God Mode (F1 - Player Heroes Ignore Damage)",
          "Unlimited Air Jumps (F2)",
          "Character Move Speed x2 (F3)",
          "Infinite Stamina / Special (F4)",
          "Infinite Coins (F5 - Lock at 9,999,999)",
          "Add 100,000 Coins (F6)",
          "Infinite Items / No Item Loss (F7)",
          "Unlock All Gear Items (F8)",
          "Show All Items / World ESP (F9)",
          "One-Hit Kill on Enemies (F10)",
          "Unlock All Championships (F11)",
          "Force Save (Home)"
        ],
        "features_vi": [
          "Menu overlay trong game (Insert, dùng được chuột)",
          "Bất tử (F1 - anh hùng người chơi bỏ qua sát thương)",
          "Nhảy trên không không giới hạn (F2)",
          "Tốc độ di chuyển nhân vật x2 (F3)",
          "Thể lực / Đặc biệt vô hạn (F4)",
          "Xu vô hạn (F5 - khóa ở 9.999.999)",
          "Cộng 100.000 xu (F6)",
          "Vật phẩm vô hạn / không mất vật phẩm (F7)",
          "Mở khóa toàn bộ trang bị (F8)",
          "Hiện mọi vật phẩm / ESP thế giới (F9)",
          "Hạ gục kẻ địch một đòn (F10)",
          "Mở khóa mọi chức vô địch (F11)",
          "Lưu game cưỡng bức (Home)"
        ],
        "hotkeys": [
          {
            "key": "Insert",
            "effect": "Toggle In-Game Trainer Overlay Menu",
            "effect_vi": "Bật/tắt menu overlay trainer trong game"
          },
          {
            "key": "F1",
            "effect": "God Mode (Player heroes ignore non-helpful damage)",
            "effect_vi": "Bất tử (anh hùng người chơi bỏ qua sát thương không có lợi)"
          },
          {
            "key": "F2",
            "effect": "Unlimited Air Jumps",
            "effect_vi": "Nhảy trên không không giới hạn"
          },
          {
            "key": "F3",
            "effect": "Character Move Speed 2x",
            "effect_vi": "Tốc độ di chuyển nhân vật x2"
          },
          {
            "key": "F4",
            "effect": "Infinite Stamina / Special Energy",
            "effect_vi": "Thể lực / năng lượng đặc biệt vô hạn"
          },
          {
            "key": "F5",
            "effect": "Infinite Coins (Locks balance at 9,999,999)",
            "effect_vi": "Xu vô hạn (khóa số dư ở 9.999.999)"
          },
          {
            "key": "F6",
            "effect": "Add +100,000 Coins (Clamps at 999,999,999)",
            "effect_vi": "Cộng +100.000 xu (giới hạn ở 999.999.999)"
          },
          {
            "key": "F7",
            "effect": "Infinite Items (Prevents item stack count decreases)",
            "effect_vi": "Vật phẩm vô hạn (không cho số lượng chồng vật phẩm giảm)"
          },
          {
            "key": "F8",
            "effect": "Unlock All Gear Items in Database",
            "effect_vi": "Mở khóa toàn bộ trang bị trong cơ sở dữ liệu"
          },
          {
            "key": "F9",
            "effect": "Show All Items ESP (Markers for items, crates, barrels, targets)",
            "effect_vi": "Hiện ESP mọi vật phẩm (đánh dấu vật phẩm, thùng, thùng phuy, mục tiêu)"
          },
          {
            "key": "F10",
            "effect": "One-Hit Kill on Enemies",
            "effect_vi": "Hạ gục kẻ địch một đòn"
          },
          {
            "key": "F11",
            "effect": "Unlock All Championships",
            "effect_vi": "Mở khóa mọi chức vô địch"
          },
          {
            "key": "Home",
            "effect": "Force Save via Game SaveSystem",
            "effect_vi": "Lưu game cưỡng bức qua SaveSystem của game"
          }
        ],
        "store": "Epic Games",
        "steamUrl": "https://store.steampowered.com/app/468670",
        "gameBuild": "SpeedBrawl.exe file version 2019.4.16.14703470 (Unity 2019.4.16 Mono, x64); the installer checks the build",
        "gameBuild_vi": "SpeedBrawl.exe phiên bản 2019.4.16.14703470 (Unity 2019.4.16 Mono, x64); trình cài kiểm tra bản game",
        "tested": "Test notes: loaded in the real game through the Epic Games Launcher, all 5 Harmony patches applied with no exceptions, overlay stable on the title screen. Live checks: Add Coins (105 to 100,105) and Infinite Coins (to 9,999,999) with the HUD updating, and Insert menu. The other features have no recorded live result.",
        "tested_vi": "Ghi chú thử: đã chạy trong game thật qua Epic Games Launcher, cả 5 bản vá Harmony được áp dụng không lỗi, lớp hiển thị ổn định ở màn hình tiêu đề. Kiểm tra trực tiếp: Cộng xu (105 lên 100.105) và Xu vô hạn (lên 9.999.999) với HUD cập nhật, và menu Insert. Các tính năng khác không có kết quả kiểm tra trực tiếp được ghi lại.",
        "warnings": [
          "Offline / single-player only. The plugin tries to disable its patches in an online party, but that is a best-effort guard.",
          "God Mode, Infinite Coins and Unlimited Items can change your save: back up %USERPROFILE%\\AppData\\LocalLow\\Double Stallion\\SpeedBrawl\\ first.",
          "The installer sets ignore_disable_switch in doorstop_config.ini so the loader works when the Epic launcher starts the game (a launcher compatibility setting, not an anti-cheat bypass)."
        ],
        "warnings_vi": [
          "Chỉ dùng offline, chơi một mình. Plugin cố tắt các bản vá khi ở trong nhóm online, nhưng đây chỉ là biện pháp cố gắng hết sức.",
          "Bất tử, Xu vô hạn và Vật phẩm vô hạn có thể làm đổi bản lưu: hãy sao lưu %USERPROFILE%\\AppData\\LocalLow\\Double Stallion\\SpeedBrawl\\ trước.",
          "Trình cài đặt ignore_disable_switch trong doorstop_config.ini để bộ nạp hoạt động khi Epic launcher mở game (một thiết lập tương thích launcher, không phải vượt anti-cheat)."
        ]
      },
      {
        "id": "knightica",
        "title": "Knightica",
        "version": "v1.0.0",
        "engine": "Unity 2022 Mono",
        "injection": "BepInEx 5.4.23 + HarmonyX (winhttp.dll)",
        "thumbnail": "assets/thumbnails/knightica.jpg",
        "downloadUrl": "https://github.com/drak905/Drake-Trainer/raw/main/packages/Knightica-Trainer-v1.zip",
        "repoFolder": "trainers/26.Knightica",
        "hasTranslation": true,
        "translationName": "Vietnamese v1.0.0",
        "tags": [
          "Roguelike",
          "Auto-Battler",
          "Strategy",
          "Unity",
          "BepInEx",
          "In-Game Menu",
          "Has Translation"
        ],
        "description": "Portable BepInEx 5 & HarmonyX in-game trainer (Unity New Input System) with God Mode for Commander & Army, Gold/Reroll boosts, Infinite Money & Items, All Board Tiles & Cap 20, 1x/2x/4x Speed, Map/Enemy/Item Intel, One-Hit Kill, and full Vietnamese localization compatibility.",
        "description_vi": "Trainer trong game dùng BepInEx 5 & HarmonyX (Unity New Input System): Bất tử Chỉ Huy & Quân Đoàn, thêm +10.000 Vàng & +50 Lượt quay, Tiền & Vật phẩm vô hạn, Mở khóa toàn bộ ô bàn cờ & Sức chứa 20, Tốc độ 1x/2x/4x, Soi Bản đồ/Địch/Vật phẩm, Hạ gục 1 đòn và tương thích song song bản Việt hóa.",
        "features": [
          "In-Game Overlay Menu (Insert / Home, Draggable OnGUI)",
          "God Mode for Player Commander & Army (F1)",
          "Add +10,000 Gold & +50 Free Rerolls (F2)",
          "Unlimited Money & Infinite Consumable Items (F3)",
          "Unlimited Rerolls, Unlock All Board Tiles & Cap 20 (F4)",
          "Unit & Battle Speed Cycle 1x / 2x / 4x (F5)",
          "Map Steps (incl. Hidden), Enemy & Item Intel Panel (F6)",
          "One-Hit Kill + Win Battle Now (F7)",
          "Level Up Shop & Troop XP (F8)",
          "Unlock All Commanders & Codex (F9)"
        ],
        "features_vi": [
          "Menu overlay trong game (Insert / Home, kéo thả chuột)",
          "Bất tử cho Chỉ Huy & Quân Đoàn người chơi (F1)",
          "Cộng +10.000 Vàng & +50 Lượt quay miễn phí (F2)",
          "Tiền vô hạn & Vật phẩm tiêu hao không mất (F3)",
          "Quay lại vô hạn, Mở toàn bộ ô bàn cờ & Sức chứa 20 (F4)",
          "Chuyển tốc độ đơn vị & trận đấu 1x / 2x / 4x (F5)",
          "Bảng soi Chặng bản đồ (cả chặng ẩn), Địch & Vật phẩm (F6)",
          "Hạ gục 1 đòn + Thắng trận ngay (F7)",
          "Tăng cấp Cửa hàng & Kinh nghiệm Quân đoàn (F8)",
          "Mở khóa toàn bộ Chỉ Huy & Bách khoa (F9)"
        ],
        "hotkeys": [
          {
            "key": "Insert / Home",
            "effect": "Toggle In-Game Trainer Overlay Menu",
            "effect_vi": "Bật/tắt menu overlay trainer trong game"
          },
          {
            "key": "F1",
            "effect": "God Mode (Immortal Commander & invincible TeamID 1 troops)",
            "effect_vi": "Bất tử (Chỉ Huy bất tử & toàn bộ quân phe người chơi miễn sát thương)"
          },
          {
            "key": "F2",
            "effect": "Add +10,000 Gold / Currencies & +50 Free Rerolls (skips HP)",
            "effect_vi": "Cộng +10.000 Vàng / Tiền tệ & +50 Lượt quay (bỏ qua Máu)"
          },
          {
            "key": "F3",
            "effect": "Unlimited Money & Infinite Items (CanBuy = true, blocks spend/expire)",
            "effect_vi": "Tiền & Vật phẩm vô hạn (luôn đủ tiền mua, chặn trừ tiền & hết hạn)"
          },
          {
            "key": "F4",
            "effect": "Unlimited Rerolls, Unlock All Board Tiles & Max Cap 20",
            "effect_vi": "Quay lại vô hạn, mở toàn bộ ô bàn cờ & nâng giới hạn đơn vị lên 20"
          },
          {
            "key": "F5",
            "effect": "Cycle Unit & Battle Speed (1x -> 2x -> 4x)",
            "effect_vi": "Chuyển tốc độ di chuyển & trận đấu (1x -> 2x -> 4x)"
          },
          {
            "key": "F6",
            "effect": "Map Steps, Enemy Squads & Shop/Item Intel Overlay",
            "effect_vi": "Hiện bảng soi Chặng bản đồ, Đội hình địch & Vật phẩm cửa hàng"
          },
          {
            "key": "F7",
            "effect": "One-Hit Kill on Enemies (includes Win Battle Now button)",
            "effect_vi": "Hạ gục kẻ địch một đòn (kèm nút Thắng trận ngay trong menu)"
          },
          {
            "key": "F8",
            "effect": "Level Up Shop & Grant Full XP to Active Formations",
            "effect_vi": "Nâng cấp Cửa hàng & cộng đầy XP cho đội hình đang ra trận"
          },
          {
            "key": "F9",
            "effect": "Unlock All Commanders & Codex Entries (UnlockableDatabase)",
            "effect_vi": "Mở khóa toàn bộ Chỉ Huy & mục Bách khoa trong cơ sở dữ liệu"
          }
        ],
        "store": "Epic Games",
        "steamUrl": "https://store.steampowered.com/app/3093400",
        "gameBuild": "Unity 2022.3.62f2 Mono x64 (Knightica.exe SHA-256 4266A9BC...EC6D)",
        "gameBuild_vi": "Unity 2022.3.62f2 Mono x64 (Knightica.exe SHA-256 4266A9BC...EC6D)",
        "tested": "Test notes: all 21 trainer hooks and 8 Vietnamese hooks patched with no error; the self-test report is PASS_READY_FOR_HUMAN (combat, economy, board, speed and map checks passed). Screenshots confirmed the overlay and the Vietnamese letters at the same time.",
        "tested_vi": "Ghi chú thử: cả 21 hook của trainer và 8 hook Việt hóa được vá không lỗi; báo cáo tự kiểm thử là PASS_READY_FOR_HUMAN (đạt các mục chiến đấu, kinh tế, bàn cờ, tốc độ và bản đồ). Ảnh chụp xác nhận lớp hiển thị và chữ Việt hiện cùng lúc.",
        "warnings": [
          "Uses the New Input System. Works next to the Vietnamese pack: both share BepInEx 5.4.23.3."
        ],
        "warnings_vi": [
          "Dùng Input System mới. Chạy cùng bản Việt hóa: cả hai dùng chung BepInEx 5.4.23.3."
        ],
        "pack": {
          "version": "v1.0.0",
          "url": "https://github.com/drak905/Drake-Trainer/raw/main/packages/Knightica-Vietnamese-v1.zip",
          "summary": "BepInEx plugin that adds Tiếng Việt to the game's own language list: all 1,816 strings (UI, Commanders, Troops, Items, Spells, World and Codex) with a Noto Sans SDF font set (134 accented characters). In Settings > Language choose Tiếng Việt. No game file is modified. Self-test passed (8 of 8 hooks, 6 of 6 tables loaded, 0 missing glyphs) and a screenshot confirmed the letters. Epic build; works with the trainer.",
          "summary_vi": "Plugin BepInEx thêm Tiếng Việt vào danh sách ngôn ngữ của chính game: đủ 1.816 chuỗi (giao diện, Chỉ Huy, Binh Chủng, Vật Phẩm, Phép Thuật, Thế Giới và Bách Khoa) kèm bộ font Noto Sans SDF (134 ký tự có dấu). Trong Settings > Language hãy chọn Tiếng Việt. Không sửa file game nào. Tự kiểm thử đạt (8/8 hook, 6/6 bảng được nạp, 0 ký tự thiếu) và ảnh chụp xác nhận chữ hiển thị đúng. Bản Epic; dùng chung được với trainer."
        }
      },
      {
        "id": "mark-of-the-deep",
        "title": "Mark of the Deep",
        "version": "v1.0.0",
        "engine": "Unreal Engine 5",
        "injection": "UE4SS Lua Mod (dwmapi.dll)",
        "thumbnail": "assets/thumbnails/mark-of-the-deep.jpg",
        "downloadUrl": "https://github.com/drak905/Drake-Trainer/raw/main/packages/MarkOfTheDeep-Trainer-v1.zip",
        "repoFolder": "trainers/27.Mark-of-the-Deep",
        "hasTranslation": true,
        "translationName": "Vietnamese v1.0.0",
        "tags": [
          "Metroidvania",
          "Action-Adventure",
          "Unreal Engine",
          "UE4SS",
          "In-Game Menu",
          "Has Translation"
        ],
        "description": "Portable UE4SS (v4.0.0) Lua trainer for Mark of the Deep (Epic Games build 2.3.6, single-player) with an in-game panel, one F-key per feature, and a Vietnamese language pack. No game file is changed; the installer finds the Epic install on any drive.",
        "description_vi": "Trainer Lua dùng UE4SS (v4.0.0) cho Mark of the Deep (bản Epic Games 2.3.6, chơi một người) với bảng điều khiển trong game, mỗi tính năng một phím F và kèm gói Việt hóa. Không sửa file game nào; trình cài đặt tự tìm game Epic trên mọi ổ đĩa.",
        "features": [
          "God Mode (F1)",
          "Add +5,000 Gold (F2)",
          "Unlimited Money & Items (F3)",
          "Unlimited Jump, press J (F4)",
          "2x Move Speed (F5)",
          "Show Full Map (F6)",
          "Infinite SP / Soul (F7)",
          "Full Heal (F8)",
          "Unlock All Abilities, Firearms & Trinkets (F9)",
          "Kill Nearby Enemies (F10)",
          "In-game panel (F11 hides / shows)"
        ],
        "features_vi": [
          "Bất tử (F1)",
          "Cộng +5.000 vàng (F2)",
          "Tiền & vật phẩm vô hạn (F3)",
          "Nhảy không giới hạn, nhấn J (F4)",
          "Tốc độ di chuyển x2 (F5)",
          "Hiện toàn bộ bản đồ (F6)",
          "SP / Linh hồn vô hạn (F7)",
          "Hồi đầy máu (F8)",
          "Mở khóa mọi kỹ năng, súng & trang sức (F9)",
          "Hạ gục kẻ địch xung quanh (F10)",
          "Bảng trong game (F11 ẩn / hiện)"
        ],
        "hotkeys": [
          {
            "key": "F1",
            "effect": "God Mode (all damage blocked, nothing written to the save)",
            "effect_vi": "Bất tử (chặn mọi sát thương, không ghi gì vào file save)"
          },
          {
            "key": "F2",
            "effect": "Add +5,000 gold per press",
            "effect_vi": "Cộng +5.000 vàng mỗi lần nhấn"
          },
          {
            "key": "F3",
            "effect": "Unlimited Money & Items (gold 99,999; ores, ingots, weapon parts and chunks 99)",
            "effect_vi": "Tiền & vật phẩm vô hạn (vàng 99.999; quặng, thỏi, linh kiện và mảnh vũ khí 99)"
          },
          {
            "key": "F4",
            "effect": "Unlimited Jump: press J to jump again on the ground or in the air",
            "effect_vi": "Nhảy không giới hạn: nhấn J để nhảy tiếp, cả trên mặt đất lẫn trên không"
          },
          {
            "key": "F5",
            "effect": "2x Character Move Speed",
            "effect_vi": "Tốc độ di chuyển nhân vật x2"
          },
          {
            "key": "F6",
            "effect": "Show Full Map (open the map to see every area and connection)",
            "effect_vi": "Hiện toàn bộ bản đồ (mở bản đồ để thấy mọi khu vực và đường nối)"
          },
          {
            "key": "F7",
            "effect": "Infinite SP (Soul)",
            "effect_vi": "SP (Linh hồn) vô hạn"
          },
          {
            "key": "F8",
            "effect": "Full Heal",
            "effect_vi": "Hồi đầy máu"
          },
          {
            "key": "F9",
            "effect": "Unlock All Abilities, Firearms & Trinkets (saved by the game)",
            "effect_vi": "Mở khóa mọi kỹ năng, súng và trang sức (game sẽ lưu lại)"
          },
          {
            "key": "F10",
            "effect": "Kill Nearby Enemies (radius 2,500)",
            "effect_vi": "Hạ gục kẻ địch xung quanh (bán kính 2.500)"
          },
          {
            "key": "F11",
            "effect": "Hide / show the trainer panel",
            "effect_vi": "Ẩn / hiện bảng trainer"
          }
        ],
        "store": "Epic Games",
        "steamUrl": "https://store.steampowered.com/app/1933370",
        "gameBuild": "Epic build 2.3.6 (Unreal Engine 5.6.1, unencrypted paks), UE4SS 4.0.0",
        "gameBuild_vi": "Bản Epic 2.3.6 (Unreal Engine 5.6.1, file pak không mã hóa), UE4SS 4.0.0",
        "tested": "Test notes: seen live in the game: F1 god mode, F2 add gold, F3 unlimited money and items (including a simulated shop spend), F4 jump, F5 speed x2, F6 full map (all 21 areas), F7 infinite SP, F8 full heal, F9 unlock abilities, firearms and trinkets, F10 kill nearby enemies (a BrokenGolem went from HP 192 to 0), F11 panel. Not tested: starting from the Epic launcher itself.",
        "tested_vi": "Ghi chú thử: đã thấy trực tiếp trong game: F1 bất tử, F2 cộng vàng, F3 tiền và vật phẩm vô hạn (gồm cả một lần tiêu tiền cửa hàng giả lập), F4 nhảy, F5 tốc độ x2, F6 toàn bản đồ (cả 21 khu), F7 SP vô hạn, F8 hồi đầy máu, F9 mở khóa kỹ năng, súng và trang sức, F10 giết kẻ địch gần (một BrokenGolem từ 192 máu xuống 0), F11 bảng. Chưa thử: khởi động từ chính Epic launcher.",
        "warnings": [
          "Single-player only. F9 (unlock abilities, firearms, trinkets) is saved by the game.",
          "Antivirus may flag the UE4SS loader DLL."
        ],
        "warnings_vi": [
          "Chỉ dùng khi chơi một mình. F9 (mở khóa kỹ năng, súng, trang sức) được game lưu lại.",
          "Phần mềm diệt virus có thể báo DLL bộ nạp UE4SS."
        ],
        "pack": {
          "version": "v1.0.0",
          "url": "https://github.com/drak905/Drake-Trainer/raw/main/packages/MarkOfTheDeep-Vietnamese-v1.zip",
          "summary": "Replaces the game's English text table with Vietnamese: all 3,221 strings (menus, dialogue, journals, quests, items), plus the Cardo font with 64 added Vietnamese letters. No UE4SS and no game file is edited. Keep Options > Gameplay > Language on English: the pack replaces the English text. The language dropdown still reads English. Tested with game 2.3.6, started directly from the shipping exe; start from the Epic launcher and NPC dialogue text are not tested. After a game update run Install.bat again.",
          "summary_vi": "Thay bảng chữ tiếng Anh của game bằng bản dịch Việt: đủ 3.221 chuỗi (menu, hội thoại, nhật ký, nhiệm vụ, vật phẩm), cùng font Cardo được thêm 64 chữ cái tiếng Việt. Không cần UE4SS, không sửa file game nào. Hãy để Options > Gameplay > Language là English: gói thay chữ tiếng Anh bằng tiếng Việt. Ô chọn ngôn ngữ vẫn hiện English. Đã thử với game 2.3.6, chạy thẳng từ exe shipping; chưa thử khi mở từ Epic launcher và chữ hội thoại NPC. Sau khi game cập nhật hãy chạy lại Install.bat."
        }
      },
      {
        "id": "rogue-legacy",
        "title": "Rogue Legacy",
        "version": "v1.0.0",
        "engine": ".NET 4.0 x86 (FNA)",
        "injection": "RLModLoader AppDomainManager + HarmonyX",
        "thumbnail": "assets/thumbnails/roguelegacy.jpg",
        "downloadUrl": "https://github.com/drak905/Drake-Trainer/raw/main/packages/RogueLegacy-Trainer-v1.zip",
        "repoFolder": "trainers/28.Rogue-Legacy",
        "hasTranslation": true,
        "translationName": "Vietnamese v1.0.0",
        "tags": [
          "Roguelike",
          "Platformer",
          "Action",
          "In-Game Menu",
          "Has Translation"
        ],
        "description": "Portable .NET 4.0 AppDomainManager + HarmonyX in-game overlay trainer with independent God Mode, +50k Gold boost, Infinite Money/Mana/Carry Weight, Unlimited Jump & Air Dash, 1x/2x/3x Move Speed, Full Map Reveal & Chest/Drop ESP, One-Hit Kill, and full Vietnamese localization coexistence.",
        "description_vi": "Trainer overlay trong game dùng .NET 4.0 AppDomainManager + HarmonyX: Bất tử độc lập, +50.000 Vàng, Tiền/Mana/Tải trọng vô hạn, Nhảy & Lướt trên không vô hạn, Tốc độ di chuyển 1x/2x/3x, Mở toàn bản đồ & ESP Rương/Vật phẩm, Hạ gục 1 đòn và tương thích song song bản Việt hóa.",
        "features": [
          "In-Game Overlay Menu (Insert / Home, Draggable)",
          "God Mode (F1 - Independent of One-Hit Kill)",
          "Add +50,000 Gold (F2)",
          "Unlimited Money, Infinite Mana & 9999 Carry Weight (F3)",
          "Unlimited Double Jump & Air Dash (F4)",
          "Character Move Speed Cycle 1x / 2x / 3x (F5)",
          "Full Map Reveal, Chest/Enemy Markers & World Item ESP (F6)",
          "One-Hit Kill on Enemies (F7)",
          "Unlock All Blueprints & Runes (F8)",
          "Unlock All Rune Abilities (F9) + Full Heal, Max Manor & Kill Room"
        ],
        "features_vi": [
          "Menu overlay trong game (Insert / Home, kéo thả chuột)",
          "Bất tử (F1 - tách biệt hoàn toàn khỏi One-Hit Kill)",
          "Cộng +50.000 Vàng (F2)",
          "Vàng vô hạn, Mana vô hạn & Tải trọng 9999 (F3)",
          "Nhảy kép & Lướt trên không vô hạn (F4)",
          "Tốc độ di chuyển nhân vật 1x / 2x / 3x (F5)",
          "Mở toàn bộ bản đồ, Đánh dấu rương/địch & ESP Vật phẩm (F6)",
          "Hạ gục kẻ địch một đòn (F7)",
          "Mở khóa toàn bộ Bản Thiết Kế & Cổ Ngữ (F8)",
          "Mở khóa toàn bộ Năng lực Cổ Ngữ (F9) + Hồi đầy, Max Lâu Đài & Dọn phòng"
        ],
        "hotkeys": [
          {
            "key": "Insert / Home",
            "effect": "Toggle In-Game Trainer Overlay Menu",
            "effect_vi": "Bật/tắt menu overlay trainer trong game"
          },
          {
            "key": "F1",
            "effect": "God Mode (Blocks HitPlayer damage & knockback)",
            "effect_vi": "Bất tử (chặn sát thương & đẩy lùi trong HitPlayer)"
          },
          {
            "key": "F2",
            "effect": "Add +50,000 Gold & refresh active shop/HUD text",
            "effect_vi": "Cộng +50.000 Vàng & làm mới ngay HUD/cửa hàng"
          },
          {
            "key": "F3",
            "effect": "Unlimited Gold (>= 999,999), Infinite Mana & Max Weight 9999",
            "effect_vi": "Vàng vô hạn (>= 999.999), Mana vô hạn & Tải trọng tối đa 9999"
          },
          {
            "key": "F4",
            "effect": "Unlimited Double Jumps & Air Dashes",
            "effect_vi": "Nhảy kép & Lướt trên không vô hạn"
          },
          {
            "key": "F5",
            "effect": "Cycle Character Move Speed (1x -> 2x -> 3x)",
            "effect_vi": "Đổi tốc độ di chuyển nhân vật (1x -> 2x -> 3x)"
          },
          {
            "key": "F6",
            "effect": "Reveal All Rooms/Chests/Enemies & Draw World Item ESP",
            "effect_vi": "Hiện toàn bộ phòng/rương/địch trên bản đồ & vẽ ESP vật phẩm rơi"
          },
          {
            "key": "F7",
            "effect": "One-Hit Kill on Enemies (9,999,999 dmg)",
            "effect_vi": "Hạ gục kẻ địch một đòn (9.999.999 sát thương)"
          },
          {
            "key": "F8",
            "effect": "Unlock All Blueprints (5x15) & Runes (5x11)",
            "effect_vi": "Mở khóa toàn bộ Bản Thiết Kế (5x15) & Cổ Ngữ (5x11)"
          },
          {
            "key": "F9",
            "effect": "Toggle Unlock All Rune Abilities (5x stacks)",
            "effect_vi": "Bật/tắt mở khóa toàn bộ năng lực Cổ Ngữ (x5 cộng dồn)"
          }
        ],
        "store": "Epic Games",
        "steamUrl": "https://store.steampowered.com/app/241600",
        "gameBuild": "v1.4.1e (.NET Framework 4.0 x86, FNA 22.3.0.0)",
        "gameBuild_vi": "v1.4.1e (.NET Framework 4.0 x86, FNA 22.3.0.0)",
        "tested": "Test notes: all 13 Harmony hooks OK; the live self-test report is PASS_READY_FOR_HUMAN (combat, economy, movement and map checks passed), clean exit, and a screenshot showed the overlay and the Vietnamese title screen together.",
        "tested_vi": "Ghi chú thử: cả 13 hook Harmony đều OK; báo cáo tự kiểm thử trực tiếp là PASS_READY_FOR_HUMAN (đạt các mục chiến đấu, kinh tế, di chuyển và bản đồ), thoát sạch, và ảnh chụp cho thấy lớp hiển thị cùng màn hình tiêu đề tiếng Việt.",
        "warnings": [
          "32-bit (x86) game. Works next to the Vietnamese pack: both share the RLModLoader."
        ],
        "warnings_vi": [
          "Game 32-bit (x86). Chạy cùng bản Việt hóa: cả hai dùng chung RLModLoader."
        ],
        "pack": {
          "version": "v1.0.0",
          "url": "https://github.com/drak905/Drake-Trainer/raw/main/packages/RogueLegacy-Vietnamese-v1.zip",
          "summary": "AppDomainManager + HarmonyX plugin that adds Tiếng Việt to Options > Language (on by default after install): all 1,619 LocStrings strings, drawn with 4 FNA Noto Sans fonts built at run time (134 accented characters, 0 missing). No game file is modified. Epic build v1.4.1e (32-bit). Works with the trainer: both share the RLModLoader.",
          "summary_vi": "Plugin AppDomainManager + HarmonyX thêm Tiếng Việt vào Options > Language (bật sẵn sau khi cài): đủ 1.619 chuỗi LocStrings, vẽ bằng 4 font FNA Noto Sans dựng lúc chạy (134 ký tự có dấu, 0 ký tự thiếu). Không sửa file game nào. Bản Epic v1.4.1e (32-bit). Dùng chung được với trainer: cả hai dùng chung RLModLoader."
        }
      },
      {
        "id": "wonder-boy-dragons-trap",
        "title": "Wonder Boy: The Dragon's Trap",
        "version": "v1.0.0",
        "engine": "Custom Engine (emulated Master System)",
        "injection": "Native Proxy DLL (winmm.dll) + MinHook + ImGui DX11",
        "thumbnail": "assets/thumbnails/wonder-boy-dragons-trap.jpg",
        "downloadUrl": "https://github.com/drak905/Drake-Trainer/raw/main/packages/WonderBoyDT-Trainer-v1.zip",
        "repoFolder": "trainers/29.Wonder-Boy-The-Dragons-Trap",
        "hasTranslation": true,
        "translationName": "Vietnamese v1.0.0",
        "tags": [
          "Platformer",
          "Action-Adventure",
          "Metroidvania",
          "Native C++",
          "ImGui Overlay",
          "In-Game Menu",
          "Has Translation"
        ],
        "description": "Portable native winmm.dll proxy trainer with its own Dear ImGui menu (F10) for Wonder Boy: The Dragon's Trap (Epic Games build 1.03g, DX11 wb.exe, single-player), plus a Vietnamese language pack. It edits the running game's memory only and changes no game file; the installer finds the Epic install on any drive.",
        "description_vi": "Trainer dùng DLL proxy winmm.dll gốc với menu Dear ImGui riêng (F10) cho Wonder Boy: The Dragon's Trap (bản Epic Games 1.03g, wb.exe DX11, chơi một người), kèm gói Việt hóa. Chỉ sửa bộ nhớ game đang chạy, không sửa file game nào; trình cài đặt tự tìm game Epic trên mọi ổ đĩa.",
        "features": [
          "In-game menu (F10)",
          "God Mode (F3)",
          "Add Gold (F4)",
          "Unlimited Money & Items (F5)",
          "Unlimited Jump (F6)",
          "2x Move Speed (F7)",
          "Reveal All Locations (F11)",
          "Get All 6 Stones (F12)",
          "One-Hit Kill (menu, experimental)"
        ],
        "features_vi": [
          "Menu trong game (F10)",
          "Bất tử (F3)",
          "Cộng vàng (F4)",
          "Tiền & vật phẩm vô hạn (F5)",
          "Nhảy không giới hạn (F6)",
          "Tốc độ di chuyển x2 (F7)",
          "Mở toàn bộ địa điểm (F11)",
          "Nhận đủ 6 viên đá (F12)",
          "Hạ gục 1 đòn (trong menu, thử nghiệm)"
        ],
        "hotkeys": [
          {
            "key": "F10",
            "effect": "Open / close the trainer menu (mouse); every feature is also a checkbox or button there",
            "effect_vi": "Mở / đóng menu trainer (dùng chuột); mọi tính năng cũng có trong menu"
          },
          {
            "key": "F3",
            "effect": "God Mode (hits do no damage, life stays full)",
            "effect_vi": "Bất tử (bị đánh không mất máu, máu luôn đầy)"
          },
          {
            "key": "F4",
            "effect": "Add Gold (10,000 per press by default, max total 999,999)",
            "effect_vi": "Cộng vàng (mặc định 10.000 mỗi lần, tổng tối đa 999.999)"
          },
          {
            "key": "F5",
            "effect": "Unlimited Money & Items (gold 999,999, free shopping, items stay at 99)",
            "effect_vi": "Tiền & vật phẩm vô hạn (vàng 999.999, mua đồ miễn phí, vật phẩm luôn 99)"
          },
          {
            "key": "F6",
            "effect": "Unlimited Jump: press jump again in the air (every form)",
            "effect_vi": "Nhảy không giới hạn: nhấn nhảy tiếp khi ở trên không (mọi dạng nhân vật)"
          },
          {
            "key": "F7",
            "effect": "2x Character Move Speed (monsters and music keep normal speed)",
            "effect_vi": "Tốc độ di chuyển nhân vật x2 (quái và nhạc giữ tốc độ thường)"
          },
          {
            "key": "F11",
            "effect": "Reveal All Locations (the game has no item map, so this replaces Show All Items)",
            "effect_vi": "Mở toàn bộ địa điểm (game không có bản đồ vật phẩm nên thay cho Hiện mọi vật phẩm)"
          },
          {
            "key": "F12",
            "effect": "Get All 6 Stones",
            "effect_vi": "Nhận đủ 6 viên đá"
          },
          {
            "key": "Menu",
            "effect": "One-Hit Kill (experimental, not confirmed in play)",
            "effect_vi": "Hạ gục 1 đòn (thử nghiệm, chưa xác nhận khi chơi)"
          }
        ],
        "store": "Epic Games",
        "steamUrl": "https://store.steampowered.com/app/543260",
        "gameBuild": "Epic build 1.03g (wb.exe, DX11); the trainer disables itself on any other exe build",
        "gameBuild_vi": "Bản Epic 1.03g (wb.exe, DX11); trainer tự tắt với bản exe khác",
        "tested": "Test notes: seen live: F10 menu, F3 god mode against monster hits (hazards not confirmed), F4 add gold, F5 unlimited gold and items (shop buys left gold at 999,999), F6 unlimited jump (all six forms), F7 speed x2. F11 (reveal locations) and F12 (get all 6 stones) changed the save data, but the on-screen effect was not seen. One-hit kill (menu only) is experimental and not confirmed: no hit on a monster was achieved in the test. A TimeScale feature was removed because it did not work.",
        "tested_vi": "Ghi chú thử: đã thấy trực tiếp: menu F10, F3 bất tử trước đòn của quái (bẫy / hazard chưa xác nhận), F4 cộng vàng, F5 vàng và vật phẩm vô hạn (mua đồ ở cửa hàng vẫn còn 999.999 vàng), F6 nhảy không giới hạn (cả sáu dạng), F7 tốc độ x2. F11 (hiện các địa điểm) và F12 (nhận cả 6 viên đá) có đổi dữ liệu lưu nhưng chưa thấy hiệu ứng trên màn hình. Hạ gục một đòn (chỉ trong menu) là thử nghiệm và chưa xác nhận: lúc thử chưa đánh trúng được con quái nào. Tính năng TimeScale đã bị bỏ vì không hoạt động.",
        "warnings": [
          "Single-player only. It edits the running game's memory and changes no game file. Antivirus may flag the winmm.dll proxy."
        ],
        "warnings_vi": [
          "Chỉ dùng khi chơi một mình. Nó sửa bộ nhớ của game đang chạy và không đổi tệp game nào. Phần mềm diệt virus có thể báo bản proxy winmm.dll."
        ],
        "pack": {
          "version": "v1.0.0",
          "url": "https://github.com/drak905/Drake-Trainer/raw/main/packages/WonderBoyDT-Vietnamese-v1.zip",
          "summary": "Replaces the game's Swedish language file with a Vietnamese translation of 514 strings (menus, dialogue, items, passwords), plus two Dragon Viet Sans fonts with the missing Vietnamese letters. Pick tiếng việt in Options → Language. wb.exe is not edited.",
          "summary_vi": "Gói Việt hóa thay tệp ngôn ngữ Thụy Điển của game bằng bản dịch Việt: 514 chuỗi (menu, hội thoại, vật phẩm, mật khẩu), kèm hai font Dragon Viet Sans có đủ dấu tiếng Việt. Chọn tiếng việt trong Tùy chọn → Ngôn ngữ. Không sửa wb.exe."
        }
      },
      {
        "id": "neon-abyss",
        "title": "Neon Abyss",
        "version": "v1.0.0",
        "engine": "Unity 2018.4 Mono",
        "injection": "BepInEx 5.4.23.3 + Harmony (winhttp.dll)",
        "thumbnail": "assets/thumbnails/neon-abyss.jpg",
        "downloadUrl": "https://github.com/drak905/Drake-Trainer/raw/main/packages/NeonAbyss-Trainer-v1.zip",
        "repoFolder": "trainers/30.Neon-Abyss",
        "hasTranslation": true,
        "translationName": "Vietnamese v1.0.0",
        "tags": [
          "Roguelike",
          "Shooter",
          "Platformer",
          "Unity",
          "BepInEx",
          "In-Game Menu",
          "Has Translation"
        ],
        "description": "Portable BepInEx 5 + Harmony in-game trainer for Neon Abyss (Epic Games build, Unity 2018.4 Mono, single-player) with one F-key per feature and a menu on F8, plus a Vietnamese language pack. No game file is changed. Start the game through the Epic Games Launcher (it quits otherwise). Achievements are switched off while any feature is on. The trainer and the Vietnamese pack share one BepInEx core: install either alone or both, in any order.",
        "description_vi": "Trainer trong game dùng BepInEx 5 + Harmony cho Neon Abyss (bản Epic Games, Unity 2018.4 Mono, chơi một người), mỗi tính năng một phím F và menu ở F8, kèm gói Việt hóa. Không sửa file game nào. Hãy mở game bằng Epic Games Launcher (game tự thoát nếu mở trực tiếp). Thành tựu bị tắt khi có tính năng đang bật. Trainer và gói Việt hóa dùng chung một lõi BepInEx: cài riêng hoặc cài cả hai, theo thứ tự nào cũng được.",
        "features": [
          "In-game menu (F8)",
          "God Mode (F1)",
          "Add 1,000 Coins (F2)",
          "Unlimited Money & Items (F3)",
          "Unlimited Jump (F4)",
          "2x Move Speed (F5)",
          "Show All Rooms & Items on Map (F6)",
          "Heal (F7)",
          "One-Hit Kill (F9)",
          "Achievements are off while any feature is on"
        ],
        "features_vi": [
          "Menu trong game (F8)",
          "Bất tử (F1)",
          "Cộng 1.000 xu (F2)",
          "Tiền & vật phẩm vô hạn (F3)",
          "Nhảy không giới hạn (F4)",
          "Tốc độ di chuyển x2 (F5)",
          "Hiện mọi phòng & vật phẩm trên bản đồ (F6)",
          "Hồi máu (F7)",
          "Hạ gục 1 đòn (F9)",
          "Thành tựu bị tắt khi có tính năng đang bật"
        ],
        "hotkeys": [
          {
            "key": "F8",
            "effect": "Show / hide the in-game trainer menu (list with ON / OFF for every feature)",
            "effect_vi": "Ẩn / hiện menu trainer trong game (danh sách ON / OFF cho từng tính năng)"
          },
          {
            "key": "F1",
            "effect": "God Mode (player takes no damage; shown against contact hits, bullets and traps not proven)",
            "effect_vi": "Bất tử (không nhận sát thương; đã thấy với va chạm, đạn và bẫy chưa kiểm chứng)"
          },
          {
            "key": "F2",
            "effect": "Add 1,000 coins per press (the game caps coins at 999)",
            "effect_vi": "Cộng 1.000 xu mỗi lần nhấn (game giới hạn xu tối đa 999)"
          },
          {
            "key": "F3",
            "effect": "Unlimited Money & Items (coins, keys, bombs and crystal shields are not spent)",
            "effect_vi": "Tiền & vật phẩm vô hạn (xu, chìa khóa, bom và khiên pha lê không bị trừ)"
          },
          {
            "key": "F4",
            "effect": "Unlimited Jump (unlimited mid-air jumps)",
            "effect_vi": "Nhảy không giới hạn (nhảy tiếp liên tục trên không)"
          },
          {
            "key": "F5",
            "effect": "2x Character Move Speed",
            "effect_vi": "Tốc độ di chuyển nhân vật x2"
          },
          {
            "key": "F6",
            "effect": "Show all rooms and item icons on the map",
            "effect_vi": "Hiện toàn bộ phòng và biểu tượng vật phẩm trên bản đồ"
          },
          {
            "key": "F7",
            "effect": "Heal (refills hearts; crystal hearts are not created)",
            "effect_vi": "Hồi máu (đầy tim; không tạo thêm tim pha lê)"
          },
          {
            "key": "F9",
            "effect": "One-Hit Kill (hits on monsters deal 99999; bosses have scripted phases)",
            "effect_vi": "Hạ gục 1 đòn (đòn đánh vào quái gây 99999; boss có các pha theo kịch bản)"
          }
        ],
        "store": "Epic Games",
        "steamUrl": "https://store.steampowered.com/app/788100",
        "gameBuild": "Epic build (Unity 2018.4 Mono)",
        "gameBuild_vi": "Bản Epic (Unity 2018.4 Mono)",
        "tested": "Test notes: tested live only in a scratch copy with a test-only launcher-check skip (not shipped). God mode was shown against contact hits only, not bullets, traps or a real shop purchase.",
        "tested_vi": "Ghi chú thử: chỉ thử trực tiếp trong một bản sao thử nghiệm với bước bỏ qua kiểm tra launcher chỉ để thử (không đóng gói). Bất tử mới thấy với đòn va chạm, chưa thấy với đạn, bẫy hay một lần mua đồ thật.",
        "warnings": [
          "Start the game through the Epic Games Launcher: it quits otherwise. Achievements are switched off while any feature is on.",
          "The trainer and the Vietnamese pack share one BepInEx core: install either alone or both, in any order."
        ],
        "warnings_vi": [
          "Hãy mở game qua Epic Games Launcher: nếu không game sẽ thoát. Thành tựu bị tắt khi có tính năng nào đang bật.",
          "Trainer và bản Việt hóa dùng chung một lõi BepInEx: cài riêng hoặc cả hai, theo thứ tự nào cũng được."
        ],
        "pack": {
          "version": "v1.0.0",
          "url": "https://github.com/drak905/Drake-Trainer/raw/main/packages/NeonAbyss-Vietnamese-v1.zip",
          "summary": "Adds TIẾNG VIỆT to the game's language menu: 2,631 translated terms (menus, dialogue, items, descriptions), with one Vietnamese font built at run time from the LiberationSans that ships with the game. Pick TIẾNG VIỆT in Options → Language. No game file is edited; it shares the BepInEx core with the trainer, so install either alone or both. Start the game through the Epic Games Launcher.",
          "summary_vi": "Gói Việt hóa thêm mục TIẾNG VIỆT vào menu ngôn ngữ của game: 2.631 mục dịch (menu, hội thoại, vật phẩm, mô tả), dùng một font Việt tạo lúc game chạy từ LiberationSans có sẵn trong game. Chọn TIẾNG VIỆT trong Options → Language. Không sửa file game; dùng chung lõi BepInEx với trainer nên cài riêng hoặc cài cả hai đều được. Hãy mở game bằng Epic Games Launcher."
        }
      },
      {
        "id": "cris-tales",
        "title": "Cris Tales",
        "version": "v1.0.0",
        "engine": "Unity 2019 Mono",
        "injection": "BepInEx 5.4.23 + HarmonyX (winhttp.dll)",
        "thumbnail": "assets/thumbnails/cris-tales.jpg",
        "downloadUrl": "https://github.com/drak905/Drake-Trainer/raw/main/packages/CrisTales-Trainer-v1.zip",
        "repoFolder": "trainers/31.Cris-Tales",
        "hasTranslation": true,
        "translationName": "Vietnamese v1.0.0",
        "tags": [
          "JRPG",
          "Turn-Based",
          "Time Travel",
          "Unity",
          "BepInEx",
          "In-Game Menu",
          "Has Translation"
        ],
        "description": "Portable BepInEx 5 + HarmonyX in-game trainer overlay (Insert/Home) and side chest/item intel radar for Cris Tales (Unity 2019.4.9f1 Mono x64, Epic/Steam/GOG, offline single-player), plus a complete 13,000-key + 5-SRT Vietnamese language pack with dynamic Noto Sans SDF fonts. Zero vanilla files modified; both packages coexist cleanly.",
        "description_vi": "Trainer overlay trong game dùng BepInEx 5 + HarmonyX (Insert/Home) kèm bảng soi rương & vật phẩm trên bản đồ cho Cris Tales (Unity 2019.4.9f1 Mono x64, chơi offline một người), đi kèm gói Việt hóa hoàn chỉnh 13.000 chuỗi + 5 phụ đề phim với bộ font Noto Sans SDF. Không sửa bất kỳ file gốc nào và hoạt động song song với gói Việt hóa.",
        "features": [
          "In-Game Overlay Menu (Insert / Home, draggable OnGUI with party HP, Marbles & Syncro)",
          "God Mode — Party Invincible (F1)",
          "Add +50,000 Marbles / +10k / +100k Buttons (F2)",
          "Unlimited Money & Consumable Items / Free Shop (F3)",
          "Infinite MP & Max Syncro Gauge (F4)",
          "Character & Dragon Move Speed 1x / 2x / 3x (F5; 2.5D NavMesh JRPG has no jump mechanic)",
          "Show All Chests, Interactables & Exits ESP + Intel Window (F6)",
          "One-Hit Kill Enemies Only (F7)",
          "Auto Perfect Attack & Parry RTE Timing (F8)",
          "No Random Encounters (F9) + Full Heal, Instant Win Battle, 1x/2x/5x EXP/Gold Rewards & +10 Owned Items"
        ],
        "features_vi": [
          "Menu overlay trong game (Insert / Home, kéo thả tự do, hiện HP đội, Ngọc Bi & Syncro)",
          "Bất tử toàn đội (F1)",
          "Cộng +50.000 Ngọc Bi cùng nút +10k / +100k (F2)",
          "Tiền & Vật phẩm vô hạn / Mua đồ miễn phí (F3)",
          "MP vô hạn & Đầy thanh Syncro (F4)",
          "Tốc độ di chuyển Nhân vật & Rồng 1x / 2x / 3x (F5; game NavMesh 2.5D không có cơ chế nhảy)",
          "Hiện mọi Rương, Vật phẩm & Cửa ra ESP + Bảng Intel (F6)",
          "Hạ gục kẻ địch một đòn (F7)",
          "Tự động Đánh & Đỡ Đòn Hoàn Hảo RTE (F8)",
          "Tắt chạm trán ngẫu nhiên (F9) + Hồi đầy, Thắng trận ngay, Nhân EXP/Vàng 1x/2x/5x & +10 Vật phẩm đang có"
        ],
        "hotkeys": [
          {
            "key": "Insert / Home",
            "effect": "Toggle In-Game Trainer Overlay Menu",
            "effect_vi": "Ẩn / hiện menu overlay trainer trong game"
          },
          {
            "key": "F1",
            "effect": "God Mode (Blocks player combat damage, adventure HP loss & lethal hits; heals party on toggle)",
            "effect_vi": "Bất tử (chặn mọi sát thương lên đội, sát thương bản đồ & đòn chí tử; hồi đầy máu khi bật)"
          },
          {
            "key": "F2",
            "effect": "Add +50,000 Marbles via InventoryManager.ModifyCurrency (+10k / +100k buttons in menu)",
            "effect_vi": "Cộng +50.000 Ngọc Bi qua InventoryManager.ModifyCurrency (có thêm nút +10k / +100k trong menu)"
          },
          {
            "key": "F3",
            "effect": "Unlimited Money & Items (Zeroes buy prices & negative spends, preserves BattleItem stacks while keeping SellItem functional)",
            "effect_vi": "Tiền & Vật phẩm vô hạn (miễn phí mua đồ, không trừ tiền và không hao vật phẩm chiến đấu khi dùng; vẫn bán đồ bình thường)"
          },
          {
            "key": "F4",
            "effect": "Infinite MP & Max Syncro Gauge",
            "effect_vi": "MP vô hạn & Đầy thanh Syncro liên tục"
          },
          {
            "key": "F5",
            "effect": "Cycle Character & Dragon Move Speed (1x -> 2x -> 3x; note: Cris Tales is a 2.5D NavMesh JRPG with no jump mechanic)",
            "effect_vi": "Đổi tốc độ di chuyển nhân vật & Rồng (1x -> 2x -> 3x; game JRPG NavMesh 2.5D không có cơ chế nhảy)"
          },
          {
            "key": "F6",
            "effect": "Show All Chests, Interactables & Exits on Map (World ESP labels + side Intel distance panel)",
            "effect_vi": "Hiện toàn bộ Rương, Vật phẩm tương tác & Lối ra trên bản đồ (nhãn ESP + bảng khoảng cách)"
          },
          {
            "key": "F7",
            "effect": "One-Hit Kill on Enemies (Ignores capture actions)",
            "effect_vi": "Hạ gục kẻ địch một đòn (trừ hành động thu phục)"
          },
          {
            "key": "F8",
            "effect": "Auto Perfect Attack & Parry (Forces RTEResult.EXCELLENT timing windows)",
            "effect_vi": "Tự động căn thời gian Đánh & Đỡ đòn Hoàn Hảo (RTEResult.EXCELLENT)"
          },
          {
            "key": "F9",
            "effect": "No Random Encounters (Skips BattleTrigger.Step)",
            "effect_vi": "Tắt chạm trán ngẫu nhiên khi di chuyển (BattleTrigger.Step)"
          },
          {
            "key": "Menu / F10",
            "effect": "Menu buttons: Full Heal Party, Instant Win Battle, 1x/2x/5x Rewards, +10 Owned Items; F10 (in VI Pack) toggles Tiếng Việt <-> English live",
            "effect_vi": "Nút menu: Hồi đầy đội, Thắng trận ngay, Nhân EXP/Vàng 1x/2x/5x, +10 Vật phẩm đang có; F10 (Gói Việt hóa) đổi nhanh Tiếng Việt <-> English"
          }
        ],
        "store": "Epic Games",
        "steamUrl": "https://store.steampowered.com/app/1079830",
        "gameBuild": "Unity 2019.4.9f1 Mono x64 (Cristales.exe)",
        "gameBuild_vi": "Unity 2019.4.9f1 Mono x64 (Cristales.exe)",
        "tested": "Test log: live coexistence run in the game folder: trainer_selftest_report.json PASS_READY_FOR_HUMAN, 22 of 22 hooks OK, live InventoryManager change 0 to 10 to 0, plus a Vietnamese self-test. A sandbox install / uninstall round trip left 0 leftovers.",
        "tested_vi": "Nhật ký thử: lần chạy cùng lúc trong thư mục game: trainer_selftest_report.json là PASS_READY_FOR_HUMAN, 22 trên 22 hook OK, InventoryManager thay đổi trực tiếp 0 lên 10 rồi về 0, kèm tự kiểm thử tiếng Việt. Vòng cài / gỡ trong môi trường thử không để lại tệp thừa nào.",
        "warnings": [
          "The game has no jump button, so F5 is a move speed. Works next to the Vietnamese pack: both share BepInEx 5.4.23.3."
        ],
        "warnings_vi": [
          "Game không có nút nhảy nên F5 là tốc độ di chuyển. Chạy cùng bản Việt hóa: cả hai dùng chung BepInEx 5.4.23.3."
        ],
        "pack": {
          "version": "v1.0.0",
          "url": "https://github.com/drak905/Drake-Trainer/raw/main/packages/CrisTales-Vietnamese-v1.zip",
          "summary": "BepInEx 5 + HarmonyX plugin translating all 13,000 Articy strings (9,951 unique English texts) and 5 cinematic SRT subtitles with 4 runtime Noto Sans SDF fonts (229 glyphs), active by default with live F10 Tiếng Việt ↔ English toggle. Zero game files modified; coexists with the trainer.",
          "summary_vi": "Plugin BepInEx 5 + HarmonyX dịch đầy đủ 13.000 chuỗi Articy (9.951 câu tiếng Anh gốc) cùng toàn bộ 5 phụ đề phim SRT sang Tiếng Việt, tự dựng 4 font Noto Sans SDF 229 ký tự lúc chạy, bật mặc định khi vào game và nhấn F10 để chuyển nhanh Tiếng Việt ↔ English. Không sửa file game gốc và chạy song song cùng Trainer."
        }
      },
      {
        "id": "enter-the-gungeon",
        "title": "Enter the Gungeon",
        "version": "v1.0.0",
        "engine": "Unity 2017.4 Mono",
        "injection": "BepInEx 5.4.23.3 + Harmony (winhttp.dll)",
        "thumbnail": "assets/thumbnails/enter-the-gungeon.jpg",
        "downloadUrl": "https://github.com/drak905/Drake-Trainer/raw/main/packages/EnterTheGungeon-Trainer-v1.zip",
        "repoFolder": "trainers/32.Enter-the-Gungeon",
        "hasTranslation": true,
        "translationName": "Vietnamese v1.0.0",
        "tags": [
          "Roguelike",
          "Shooter",
          "Unity",
          "BepInEx",
          "In-Game Menu",
          "Has Translation"
        ],
        "description": "Portable BepInEx 5 + Harmony in-game trainer for Enter the Gungeon (Epic Games build 2.1.9, Unity 2017.4 Mono, single-player) with one F-key per feature and a menu on F8, plus a Vietnamese language pack. No Epic app is needed to start the game, and no game file is changed. F4 is an unlimited dodge-roll chain (the game has no jump). F10 adds +100 Hegemony Credits and they stay in the save. The trainer and the Vietnamese pack share one BepInEx core: install either alone or both, in any order.",
        "description_vi": "Trainer trong game dùng BepInEx 5 + Harmony cho Enter the Gungeon (bản Epic Games 2.1.9, Unity 2017.4 Mono, chơi một người), mỗi tính năng một phím F và menu ở F8, kèm gói Việt hóa. Không cần mở app Epic để chạy game, và không sửa file game nào. F4 là lăn né liên tục không giới hạn (game không có nút nhảy). F10 cộng +100 Hegemony Credits và số này được lưu vào save. Trainer và gói Việt hóa dùng chung một lõi BepInEx: cài riêng hoặc cài cả hai, theo thứ tự nào cũng được.",
        "features": [
          "In-game menu (F8)",
          "God Mode (F1)",
          "Add 500 Casings (F2)",
          "Unlimited Money & Items (F3)",
          "Unlimited Dodge-Roll Chain (F4, the game has no jump)",
          "2x Move Speed (F5)",
          "Reveal Map (F6)",
          "Heal (F7)",
          "One-Hit Kill (F9)",
          "+100 Hegemony Credits, kept in the save (F10)"
        ],
        "features_vi": [
          "Menu trong game (F8)",
          "Bất tử (F1)",
          "Cộng 500 casing (F2)",
          "Tiền & vật phẩm vô hạn (F3)",
          "Lăn né không giới hạn (F4, game không có nút nhảy)",
          "Tốc độ di chuyển x2 (F5)",
          "Hiện bản đồ (F6)",
          "Hồi máu (F7)",
          "Hạ gục 1 đòn (F9)",
          "+100 Hegemony Credits, lưu vào save (F10)"
        ],
        "hotkeys": [
          {
            "key": "F8",
            "effect": "Show / hide the in-game trainer menu (list with ON / OFF for every feature)",
            "effect_vi": "Ẩn / hiện menu trainer trong game (danh sách ON / OFF cho từng tính năng)"
          },
          {
            "key": "F1",
            "effect": "God Mode (all players; shown against enemy bullets, contact hits and traps not tested)",
            "effect_vi": "Bất tử (mọi người chơi; đã thấy với đạn của quái, va chạm và bẫy chưa kiểm chứng)"
          },
          {
            "key": "F2",
            "effect": "Add 500 casings per press",
            "effect_vi": "Cộng 500 casing mỗi lần nhấn"
          },
          {
            "key": "F3",
            "effect": "Unlimited Money & Items (casings, keys, blanks and ammo are not spent)",
            "effect_vi": "Tiền & vật phẩm vô hạn (casing, chìa khóa, blank và đạn không bị trừ)"
          },
          {
            "key": "F4",
            "effect": "Unlimited dodge-roll chain (the game has no jump; start a new roll in the middle of a roll)",
            "effect_vi": "Lăn né liên tục không giới hạn (game không có nút nhảy; lăn tiếp ngay giữa lúc đang lăn)"
          },
          {
            "key": "F5",
            "effect": "2x Character Move Speed",
            "effect_vi": "Tốc độ di chuyển nhân vật x2"
          },
          {
            "key": "F6",
            "effect": "Reveal the whole floor map (every room, secret rooms too)",
            "effect_vi": "Hiện toàn bộ bản đồ tầng (mọi phòng, cả phòng bí mật)"
          },
          {
            "key": "F7",
            "effect": "Heal (hearts to full, armor to at least 6)",
            "effect_vi": "Hồi máu (đầy tim, giáp tối thiểu 6)"
          },
          {
            "key": "F9",
            "effect": "One-Hit Kill (any hit on an enemy kills it; bosses not tested)",
            "effect_vi": "Hạ gục 1 đòn (mọi đòn đánh vào quái đều giết ngay; boss chưa thử)"
          },
          {
            "key": "F10",
            "effect": "Add 100 Hegemony Credits per press (saved permanently in your save file)",
            "effect_vi": "Cộng 100 Hegemony Credits mỗi lần nhấn (được lưu vĩnh viễn vào file save)"
          }
        ],
        "store": "Epic Games",
        "steamUrl": "https://store.steampowered.com/app/311690",
        "gameBuild": "Epic build 2.1.9 (Unity 2017.4 Mono)",
        "gameBuild_vi": "Bản Epic 2.1.9 (Unity 2017.4 Mono)",
        "tested": "Not tested: co-op, contact damage and traps with God on, boss one-hit kill, pit respawn, using a blank, chest / lock with F3 keys, a real shop purchase, starting from the Epic launcher, and an install on a PC with a real Epic manifest.",
        "tested_vi": "Chưa thử: co-op, sát thương va chạm và bẫy khi bật bất tử, hạ gục trùm bằng một đòn, hồi sinh khi rơi hố, dùng blank, rương / khóa với phím F3, một lần mua đồ thật, khởi động từ Epic launcher, và cài trên máy có manifest Epic thật.",
        "warnings": [
          "God mode was shown against enemy bullets only; contact hits and traps are not tested.",
          "F10 adds Hegemony Credits and they stay in the save."
        ],
        "warnings_vi": [
          "Bất tử mới thấy với đạn của kẻ địch; va chạm và bẫy chưa thử.",
          "F10 cộng Hegemony Credits và chúng nằm lại trong bản lưu."
        ],
        "pack": {
          "version": "v1.0.0",
          "url": "https://github.com/drak905/Drake-Trainer/raw/main/packages/EnterTheGungeon-Vietnamese-v1.zip",
          "summary": "Adds TIẾNG VIỆT to Options → Gameplay → Language: 5,920 translated texts (menus, items, enemies, synergies, dialogue), with one Noto Sans font baked into a bitmap atlas. No Epic app is needed to start the game. No game file is edited; it shares the BepInEx core with the trainer, so install either alone or both.",
          "summary_vi": "Gói Việt hóa thêm mục TIẾNG VIỆT vào Options → Gameplay → Language: 5.920 đoạn dịch (menu, vật phẩm, kẻ địch, synergy, hội thoại), dùng một font Noto Sans dựng sẵn thành ảnh bitmap. Không cần mở app Epic để chạy game. Không sửa file game; dùng chung lõi BepInEx với trainer nên cài riêng hoặc cài cả hai đều được."
        }
      },
      {
        "id": "20xx",
        "title": "20XX",
        "version": "v1.0.0",
        "engine": "Custom C++ Engine (32-bit, D3D9)",
        "injection": "Native Proxy DLL (dinput8.dll) + MinHook + ImGui D3D9",
        "thumbnail": "assets/thumbnails/20xx.jpg",
        "downloadUrl": "https://github.com/drak905/Drake-Trainer/raw/main/packages/20XX-Trainer-v1.zip",
        "repoFolder": "trainers/33.20XX",
        "hasTranslation": true,
        "translationName": "Vietnamese v1.0.0",
        "tags": [
          "Platformer",
          "Roguelike",
          "Run-and-Gun",
          "Native C++",
          "ImGui Overlay",
          "In-Game Menu",
          "Has Translation"
        ],
        "description": "Portable 32-bit dinput8.dll proxy trainer with a keyboard-only in-game menu (F9) for 20XX (Epic Games build 1.42.13, single-player), plus a Vietnamese language pack. It edits the running game's memory only and changes no game file. v1 has God Mode, unlimited energy, air jumps, move speed x2, a refill key and a menu language switch. Money, items and one-hit kill are not in v1 (they are shown greyed out in the menu), and 20XX has no map screen, so there is nothing to reveal. Online score upload is not blocked: a TRAINER ON banner shows while a feature is on, so do not submit scores from that run. The Vietnamese pack replaces the Italian language (pick Tiếng Việt in Settings > Language) and works together with the trainer.",
        "description_vi": "Trainer dùng DLL proxy dinput8.dll 32-bit gốc với menu trong game chỉ dùng bàn phím (F9) cho 20XX (bản Epic Games 1.42.13, chơi một người), kèm gói Việt hóa. Chỉ sửa bộ nhớ game đang chạy, không sửa file game nào. Bản v1 có Bất tử, năng lượng vô hạn, nhảy trên không, tốc độ chạy x2, phím hồi đầy và nút đổi ngôn ngữ menu. Tiền, vật phẩm và hạ gục 1 đòn chưa có trong v1 (menu hiện chúng màu xám), và 20XX không có màn hình bản đồ nên không có gì để hiện. Việc gửi điểm lên bảng xếp hạng online không bị chặn: khi một tính năng đang bật sẽ có biểu ngữ TRAINER ON, nên đừng gửi điểm từ lượt chơi đó. Gói Việt hóa thay ngôn ngữ Ý (chọn Tiếng Việt trong Settings > Language) và dùng chung được với trainer.",
        "features": [
          "In-game menu (F9)",
          "God Mode (F1)",
          "Unlimited Energy (F3)",
          "Unlimited Jump, air jumps (F4)",
          "2x Move Speed (F5)",
          "Refill Health & Energy (F7)",
          "Menu language VI / EN (F11)"
        ],
        "features_vi": [
          "Menu trong game (F9)",
          "Bất tử (F1)",
          "Năng lượng vô hạn (F3)",
          "Nhảy không giới hạn, nhảy trên không (F4)",
          "Tốc độ di chuyển x2 (F5)",
          "Hồi đầy máu và năng lượng (F7)",
          "Ngôn ngữ menu VI / EN (F11)"
        ],
        "hotkeys": [
          {
            "key": "F9",
            "effect": "Show / hide the in-game trainer menu (keyboard only, no mouse)",
            "effect_vi": "Ẩn / hiện menu trainer trong game (chỉ dùng bàn phím, không dùng chuột)"
          },
          {
            "key": "F1",
            "effect": "God Mode (health is topped up about 100 times a second while you are alive; it does not revive you; pits and instant kills not tested)",
            "effect_vi": "Bất tử (máu được bù đầy khoảng 100 lần mỗi giây khi còn sống; không hồi sinh; hố và đòn chết ngay chưa kiểm chứng)"
          },
          {
            "key": "F3",
            "effect": "Unlimited energy (the power bar stays full; money is not covered)",
            "effect_vi": "Năng lượng vô hạn (thanh năng lượng luôn đầy; không áp dụng cho tiền)"
          },
          {
            "key": "F4",
            "effect": "Unlimited jump (air jumps: every Space press jumps again, also in the air)",
            "effect_vi": "Nhảy không giới hạn (nhảy trên không: mỗi lần nhấn Space là nhảy tiếp, cả khi đang ở trên không)"
          },
          {
            "key": "F5",
            "effect": "2x Character Move Speed (also doubles conveyors and knock-back)",
            "effect_vi": "Tốc độ di chuyển nhân vật x2 (băng chuyền và lực đẩy lùi cũng nhân đôi)"
          },
          {
            "key": "F7",
            "effect": "Refill health and energy (one press)",
            "effect_vi": "Hồi đầy máu và năng lượng (nhấn một lần)"
          },
          {
            "key": "F11",
            "effect": "Menu language: Tiếng Việt / English",
            "effect_vi": "Ngôn ngữ của menu: Tiếng Việt / English"
          }
        ],
        "store": "Epic Games",
        "steamUrl": "https://store.steampowered.com/app/322110",
        "gameBuild": "Epic build 1.42.13 (custom C++ engine, 32-bit, D3D9)",
        "gameBuild_vi": "Bản Epic 1.42.13 (engine C++ riêng, 32-bit, D3D9)",
        "tested": "Limits: God Mode against instant kills, pits and bosses; score upload with the trainer on; speed x2 with conveyors and boss rooms; F4 in 2-player; the Steam build; and the real-folder uninstall of the final DLL are not tested.",
        "tested_vi": "Giới hạn: chưa thử Bất tử với đòn chết tức thì, hố và trùm; việc tải điểm lên khi bật trainer; tốc độ x2 với băng chuyền và phòng trùm; F4 khi chơi 2 người; bản Steam; và việc gỡ DLL cuối cùng trong thư mục game thật.",
        "warnings": [
          "Online score upload is not blocked. A TRAINER ON banner shows while a feature is on: do not submit scores from that run.",
          "The installer checks the exe hash only and the uninstaller removes only its own files."
        ],
        "warnings_vi": [
          "Việc tải điểm lên mạng không bị chặn. Biểu ngữ TRAINER ON hiện khi có tính năng đang bật: đừng gửi điểm từ ván đó.",
          "Trình cài chỉ kiểm tra mã băm của exe và trình gỡ chỉ xóa các tệp của chính nó."
        ],
        "pack": {
          "version": "v1.0.0",
          "url": "https://github.com/drak905/Drake-Trainer/raw/main/packages/20XX-Vietnamese-v1.zip",
          "summary": "Replaces the game's Italian language with Tiếng Việt: 1,894 translated cells in 10 data files, plus 47 font atlases extended with 100 Vietnamese glyphs. Pick Tiếng Việt in Settings > Language (after Português). A backup is kept and Uninstall.bat restores the files by hash; Epic Verify also brings Italian back. Not seen in game: pickup text, shop, boss intro. Works together with the trainer.",
          "summary_vi": "Gói Việt hóa thay ngôn ngữ Ý của game bằng tiếng Việt: 1.894 ô dịch trong 10 file dữ liệu, cùng 47 bảng font được thêm 100 ký tự có dấu. Chọn Tiếng Việt trong Settings > Language (sau Português). Có sao lưu và Uninstall.bat khôi phục theo mã băm; Epic Verify cũng trả lại tiếng Ý. Chưa xem trong game: chữ nhặt đồ, cửa hàng, giới thiệu boss. Dùng chung được với trainer."
        }
      },
      {
        "id": "next-up-hero",
        "title": "Next Up Hero",
        "version": "v1.0.0",
        "engine": "Unity 2017.1 Mono",
        "injection": "BepInEx 5.4.23.3 + Harmony (winhttp.dll)",
        "thumbnail": "assets/thumbnails/next-up-hero.jpg",
        "downloadUrl": "https://github.com/drak905/Drake-Trainer/raw/main/packages/NextUpHero-Trainer-v1.zip",
        "repoFolder": "trainers/34.Next-Up-Hero",
        "hasTranslation": true,
        "translationName": "Vietnamese v1.0.0",
        "tags": [
          "Action",
          "Roguelike",
          "Unity",
          "BepInEx",
          "Offline Only",
          "In-Game Menu",
          "Has Translation"
        ],
        "description": "Portable BepInEx 5 + Harmony in-game trainer for Next Up Hero (Epic Games build 1.0.5, Unity 2017.1 Mono) with one F-key per feature and a menu on F9, plus a Vietnamese language pack. OFFLINE ONLY: it works only in the game's own offline mode (press F12 on the title screen, or click START when the game has no Epic account ID). Online it is off and changes nothing. The game has no jump and no map, so F5 is an unlimited dash and F7 / F8 are pickup markers and a wide camera. Tokens are the game's money. God Mode and One-Hit Kill were tested by calling the game's own damage method, not in real fights and not against bosses. Tokens and items go into the local offline save, which the game may upload to its server when you sign in later: use a save you do not mind about. No game file is changed; the installer refuses any other game build.",
        "description_vi": "Trainer BepInEx 5 + Harmony chạy ngay trong game cho Next Up Hero (bản Epic Games 1.0.5, Unity 2017.1 Mono), mỗi tính năng một phím F và menu ở phím F9, kèm gói Việt hóa. CHỈ DÙNG OFFLINE: trainer chỉ hoạt động trong chế độ offline có sẵn của game (bấm F12 ở màn hình tiêu đề, hoặc bấm START khi game không có ID tài khoản Epic). Khi online nó tắt và không đổi gì. Game không có nút nhảy và không có bản đồ, nên F5 là lướt (dash) không giới hạn, F7 / F8 là đánh dấu vật phẩm và camera rộng. Token là tiền của game. Bất tử và Hạ gục 1 đòn mới được thử bằng cách gọi hàm tính sát thương của chính game, chưa thử trong trận đánh thật và chưa thử với boss. Token và vật phẩm được ghi vào save offline trên máy; game có thể tải save này lên máy chủ khi bạn đăng nhập sau này, nên hãy dùng save bạn không tiếc. Không sửa file game nào; trình cài từ chối mọi bản game khác.",
        "features": [
          "In-game menu (F9, Shift+F9 VI / EN)",
          "God Mode (F1)",
          "Heal (F2)",
          "Add 1000 Tokens (F3)",
          "Unlimited Tokens (F4)",
          "Unlimited Dash (F5, the game has no jump)",
          "2x Move Speed (F6)",
          "Pickup Markers (F7, the game has no map)",
          "Wide Camera (F8)",
          "One-Hit Kill (F10)",
          "Unlock All Items (F11)",
          "Go Offline (F12)"
        ],
        "features_vi": [
          "Menu trong game (F9, Shift+F9 VI / EN)",
          "Bất tử (F1)",
          "Hồi máu (F2)",
          "Thêm 1000 token (F3)",
          "Token không giới hạn (F4)",
          "Lướt không giới hạn (F5, game không có nút nhảy)",
          "Tốc độ di chuyển x2 (F6)",
          "Đánh dấu vật phẩm (F7, game không có bản đồ)",
          "Camera rộng (F8)",
          "Hạ gục 1 đòn (F10)",
          "Mở khóa mọi vật phẩm (F11)",
          "Vào chế độ offline (F12)"
        ],
        "hotkeys": [
          {
            "key": "F9",
            "effect": "Show / hide the in-game trainer menu (Shift+F9 switches the menu between Vietnamese and English)",
            "effect_vi": "Ẩn / hiện menu trainer trong game (Shift+F9 đổi menu giữa tiếng Việt và tiếng Anh)"
          },
          {
            "key": "F12",
            "effect": "Go offline (title screen). The trainer works only in the game's offline mode; online it is off and changes nothing",
            "effect_vi": "Vào chế độ offline (màn hình tiêu đề). Trainer chỉ hoạt động ở chế độ offline của game; khi online nó tắt và không đổi gì"
          },
          {
            "key": "F1",
            "effect": "God Mode (blocks damage taken; tested with the game's damage method, not in real fights or against bosses)",
            "effect_vi": "Bất tử (chặn sát thương nhận vào; đã thử bằng hàm tính sát thương của game, chưa thử trong trận đánh thật hay với boss)"
          },
          {
            "key": "F2",
            "effect": "Heal to full (one press)",
            "effect_vi": "Hồi đầy máu (nhấn một lần)"
          },
          {
            "key": "F3",
            "effect": "Add 1000 Prestige tokens and 1000 Grand tokens (one press; tokens are the game's money)",
            "effect_vi": "Thêm 1000 token Prestige và 1000 token Grand (nhấn một lần; token là tiền của game)"
          },
          {
            "key": "F4",
            "effect": "Unlimited tokens (the counts never go down while it is on)",
            "effect_vi": "Token không giới hạn (số token không giảm khi đang bật)"
          },
          {
            "key": "F5",
            "effect": "Unlimited dash (the dash meter never empties; the game has no jump)",
            "effect_vi": "Lướt (dash) không giới hạn (thanh dash không cạn; game không có nút nhảy)"
          },
          {
            "key": "F6",
            "effect": "2x Character Move Speed",
            "effect_vi": "Tốc độ di chuyển nhân vật x2"
          },
          {
            "key": "F7",
            "effect": "Pickup markers on tokens, items and chests (the game has no map)",
            "effect_vi": "Đánh dấu token, vật phẩm và rương trên màn hình (game không có bản đồ)"
          },
          {
            "key": "F8",
            "effect": "Wide camera: zooms the camera out (the game has no map; use with F7)",
            "effect_vi": "Camera rộng: kéo camera ra xa (game không có bản đồ; dùng cùng F7)"
          },
          {
            "key": "F10",
            "effect": "One-Hit Kill on enemies (tested with the game's damage method, not in real fights; bosses not tested)",
            "effect_vi": "Hạ gục 1 đòn quái thường (đã thử bằng hàm tính sát thương của game, chưa thử trong trận đánh thật; boss chưa thử)"
          },
          {
            "key": "F11",
            "effect": "Unlock all 81 items (one press; they stay in the local save)",
            "effect_vi": "Mở khóa cả 81 vật phẩm (nhấn một lần; chúng được giữ lại trong save trên máy)"
          }
        ],
        "store": "Epic Games",
        "steamUrl": "https://store.steampowered.com/app/667810",
        "gameBuild": "Epic build 1.0.5 (Unity 2017.1 Mono); the installer refuses any other build",
        "gameBuild_vi": "Bản Epic 1.0.5 (Unity 2017.1 Mono); trình cài từ chối bản khác",
        "tested": "Test log: live-tested in a scratch copy: everything except bosses and real combat hits (the damage methods were called by a test plugin). 24 of 24 sandbox install / uninstall tests passed. God Mode and One-Hit Kill were tested by calling the game's own damage method, not in real fights.",
        "tested_vi": "Nhật ký thử: đã thử trực tiếp trong bản sao thử nghiệm: mọi thứ trừ trùm và đòn đánh thật (các phương thức sát thương được gọi bằng plugin thử). 24 trên 24 bài thử cài / gỡ trong môi trường thử đều đạt. Bất tử và Hạ gục một đòn được thử bằng cách gọi phương thức sát thương của game, không phải trong trận thật.",
        "warnings": [
          "OFFLINE ONLY: it works only in the game's own offline mode (press F12 on the title screen). Online it is off and changes nothing.",
          "Tokens and items go into the local offline save, which the game may upload when you sign in later: use a save you do not mind about."
        ],
        "warnings_vi": [
          "CHỈ OFFLINE: nó chỉ hoạt động ở chế độ offline của game (bấm F12 ở màn hình tiêu đề). Khi online nó tắt và không đổi gì.",
          "Token và vật phẩm đi vào bản lưu offline cục bộ, game có thể tải lên khi bạn đăng nhập sau: hãy dùng bản lưu bạn không tiếc."
        ],
        "pack": {
          "version": "v1.0.0",
          "url": "https://github.com/drak905/Drake-Trainer/raw/main/packages/NextUpHero-Vietnamese-v1.zip",
          "summary": "Adds TIẾNG VIỆT as the game's 12th language: 1,436 translated text entries and one font family, Exo 2 (OFL license), for both of the game's text systems. On the title screen go to Options > LANGUAGE and pick TIẾNG VIỆT. No game file is edited; the installer checks the build 1.0.5 hashes; Uninstall.bat resets a saved Vietnamese language to English. Shares the BepInEx core with the trainer. Seen: title, Options, tutorial dialog, HUD, pause menu. Not seen: level-up cards, end screen, shop. The translation is machine-assisted and has not been read by a native speaker.",
          "summary_vi": "Gói Việt hóa thêm TIẾNG VIỆT làm ngôn ngữ thứ 12 của game: 1.436 mục chữ được dịch, một họ font Exo 2 (giấy phép OFL) cho cả hai hệ chữ của game. Vào Options > LANGUAGE ở màn hình tiêu đề và chọn TIẾNG VIỆT. Không sửa file game nào; trình cài kiểm tra mã băm bản 1.0.5; Uninstall.bat đưa ngôn ngữ đã lưu về English. Dùng chung lõi BepInEx với trainer. Đã xem: tiêu đề, Options, hội thoại hướng dẫn, HUD, menu tạm dừng. Chưa xem: thẻ lên cấp, màn kết thúc, cửa hàng. Bản dịch có hỗ trợ máy, chưa có người Việt bản ngữ đọc lại."
        }
      },
      {
        "id": "crashlands",
        "title": "Crashlands",
        "version": "v1.0.0",
        "engine": "GameMaker Studio 2 (YYC, 64-bit)",
        "injection": "Native Proxy DLL (winmm.dll) + MinHook + ImGui D3D11",
        "thumbnail": "assets/thumbnails/crashlands.jpg",
        "downloadUrl": "https://github.com/drak905/Drake-Trainer/raw/main/packages/Crashlands-Trainer-v1.zip",
        "repoFolder": "trainers/35.Crashlands",
        "hasTranslation": true,
        "translationName": "Vietnamese v1.0.0",
        "tags": [
          "Action RPG",
          "Crafting",
          "GameMaker",
          "Native C++",
          "ImGui Overlay",
          "In-Game Menu",
          "Has Translation"
        ],
        "description": "Portable in-game trainer for Crashlands (Epic Games build v100.0.164.0, GameMaker YYC, 64-bit): a single winmm.dll proxy with a menu on F10 and one F-key per feature. No game file is edited, and the installer refuses any other game build. START THE GAME FROM THE EPIC GAMES LAUNCHER (a direct start of the exe exits at once). Crashlands has no money and no jump, so F3 adds the item and amount you pick in the menu, and F5 is no cooldown. All features switch off in Hardcore saves. Seen working live in a new game on the tutorial ship: menu, God Mode, add resources, move speed x2, unlock recipes (game message only), teleport. NOT tested: heal, unlimited items, no cooldown and reveal map (the tutorial ship has no damage and no usable items). Cheats change your save, and stats or achievements that the game syncs online may be raised: use it at your own risk and back up %LOCALAPPDATA%\\Crashlands first. Single-player only.",
        "description_vi": "Trainer chạy ngay trong game cho Crashlands (bản Epic Games v100.0.164.0, GameMaker YYC, 64-bit): một tệp winmm.dll duy nhất, menu ở phím F10 và mỗi tính năng một phím F. Không sửa file game nào, trình cài từ chối mọi bản game khác. HÃY KHỞI ĐỘNG GAME TỪ EPIC GAMES LAUNCHER (chạy thẳng file exe thì game thoát ngay). Crashlands không có tiền và không có nút nhảy, nên F3 thêm vật phẩm và số lượng bạn chọn trong menu, còn F5 là không hồi chiêu. Mọi tính năng tự tắt trong bản lưu Hardcore. Đã thấy hoạt động trực tiếp trong game mới ở phi thuyền hướng dẫn: menu, Bất tử, thêm tài nguyên, tốc độ x2, mở khóa công thức (mới thấy thông báo của game), dịch chuyển. CHƯA thử: hồi máu, vật phẩm vô hạn, không hồi chiêu và hiện bản đồ (phi thuyền hướng dẫn không có sát thương và không có vật phẩm dùng được). Gian lận làm thay đổi bản lưu, và thống kê hoặc thành tựu mà game đồng bộ lên mạng có thể bị tăng: tự chịu rủi ro và hãy sao lưu %LOCALAPPDATA%\\Crashlands trước. Chỉ dùng khi chơi một mình.",
        "features": [
          "In-game menu (F10)",
          "God Mode (F1)",
          "Heal (F2, not tested)",
          "Add Resources (F3)",
          "Unlimited Items (F4, not tested)",
          "No Cooldown (F5, not tested; the game has no jump)",
          "2x Move Speed (F6)",
          "Reveal World Map (F7, not tested)",
          "Unlock All Recipes (F8)",
          "Teleport (F9)"
        ],
        "features_vi": [
          "Menu trong game (F10)",
          "Bất tử (F1)",
          "Hồi máu (F2, chưa thử)",
          "Thêm tài nguyên (F3)",
          "Vật phẩm vô hạn (F4, chưa thử)",
          "Không hồi chiêu (F5, chưa thử; game không có nút nhảy)",
          "Tốc độ di chuyển x2 (F6)",
          "Hiện bản đồ thế giới (F7, chưa thử)",
          "Mở khóa mọi công thức (F8)",
          "Dịch chuyển (F9)"
        ],
        "hotkeys": [
          {
            "key": "F10",
            "effect": "Show / hide the in-game trainer menu (Insert does the same). Seen working live",
            "effect_vi": "Ẩn / hiện menu trainer trong game (phím Insert cũng được). Đã thấy hoạt động trực tiếp"
          },
          {
            "key": "F1",
            "effect": "God Mode (the game's own invincibility). Seen working live",
            "effect_vi": "Bất tử (dùng cơ chế bất tử của game). Đã thấy hoạt động trực tiếp"
          },
          {
            "key": "F2",
            "effect": "Heal. NOT tested live: the tutorial ship has no damage",
            "effect_vi": "Hồi máu. CHƯA thử trực tiếp: phi thuyền hướng dẫn không có sát thương"
          },
          {
            "key": "F3",
            "effect": "Add resources: the item and amount chosen in the menu (the game has no money). Seen working live",
            "effect_vi": "Thêm tài nguyên: vật phẩm và số lượng chọn trong menu (game không có tiền). Đã thấy hoạt động trực tiếp"
          },
          {
            "key": "F4",
            "effect": "Unlimited items (using, crafting and building do not use items up). NOT tested live",
            "effect_vi": "Vật phẩm vô hạn (dùng, chế tạo, xây dựng không tốn vật phẩm). CHƯA thử trực tiếp"
          },
          {
            "key": "F5",
            "effect": "No cooldown for weapons, gadgets and healing items (the game has no jump). NOT tested live",
            "effect_vi": "Không hồi chiêu cho vũ khí, gadget và vật phẩm hồi máu (game không có nút nhảy). CHƯA thử trực tiếp"
          },
          {
            "key": "F6",
            "effect": "2x Character Move Speed. Seen working live (run distance 56 px to 110 px for the same key hold)",
            "effect_vi": "Tốc độ di chuyển nhân vật x2. Đã thấy hoạt động trực tiếp (quãng đường chạy từ 56 px lên 110 px với cùng thời gian giữ phím)"
          },
          {
            "key": "F7",
            "effect": "Reveal the world map. NOT tested live: the call ran, but the effect could not be seen on the tutorial ship",
            "effect_vi": "Hiện bản đồ thế giới. CHƯA thử trực tiếp: lệnh đã chạy nhưng chưa thấy hiệu ứng trên phi thuyền hướng dẫn"
          },
          {
            "key": "F8",
            "effect": "Unlock all recipes. Only the game's message was seen; the recipe list was not checked",
            "effect_vi": "Mở khóa mọi công thức. Mới thấy thông báo của game; chưa kiểm tra danh sách công thức"
          },
          {
            "key": "F9",
            "effect": "Teleport. Seen working live (the player moved)",
            "effect_vi": "Dịch chuyển. Đã thấy hoạt động trực tiếp (nhân vật đã di chuyển)"
          }
        ],
        "store": "Epic Games",
        "steamUrl": "https://store.steampowered.com/app/391730",
        "gameBuild": "Epic build v100.0.164.0 (GameMaker YYC, 64-bit); Vietnamese pack made for Crashlands v1.5.139",
        "gameBuild_vi": "Bản Epic v100.0.164.0 (GameMaker YYC, 64-bit); bản Việt hóa làm cho Crashlands v1.5.139",
        "tested": "Test notes: seen live in a new game on the tutorial ship: menu, God Mode, add resources, move speed x2, unlock recipes (game message only), teleport. Not tested: heal, unlimited items, no cooldown and reveal map (the tutorial ship has no damage and no usable items).",
        "tested_vi": "Ghi chú thử: đã thấy trực tiếp trong game mới ở phi thuyền hướng dẫn: menu, Bất tử, thêm tài nguyên, tốc độ x2, mở khóa công thức (mới thấy thông báo của game), dịch chuyển. Chưa thử: hồi máu, vật phẩm vô hạn, không hồi chiêu và hiện bản đồ (phi thuyền hướng dẫn không có sát thương và không có vật phẩm dùng được).",
        "warnings": [
          "START THE GAME FROM THE EPIC GAMES LAUNCHER: a direct start of the exe exits at once. All features switch off in Hardcore saves.",
          "Cheats change your save, and stats or achievements that the game syncs online may be raised: back up %LOCALAPPDATA%\\Crashlands first.",
          "The trainer is a winmm.dll proxy, so antivirus may flag it."
        ],
        "warnings_vi": [
          "HÃY MỞ GAME TỪ EPIC GAMES LAUNCHER: chạy thẳng file exe thì game thoát ngay. Mọi tính năng tự tắt trong bản lưu Hardcore.",
          "Gian lận làm đổi bản lưu, và thống kê hoặc thành tựu mà game đồng bộ lên mạng có thể bị tăng: hãy sao lưu %LOCALAPPDATA%\\Crashlands trước.",
          "Trainer là một proxy winmm.dll nên phần mềm diệt virus có thể báo nó."
        ],
        "pack": {
          "version": "v1.0.0",
          "url": "https://github.com/drak905/Drake-Trainer/raw/main/packages/Crashlands-Vietnamese-v1.zip",
          "summary": "Puts Tiếng Việt in the place of the game's Chinese (zh-CN) language: about 8,830 text units (86,000 words: menus, items, creatures, quests and all story dialogue) in 5 json files. Crashlands.exe and data.win are not changed, and Chinese is gone while the pack is installed. In the game open Settings > Interface > Language and press Right once to reach Tiếng Việt. Seen live (on a copy): main menu, settings, mode and difficulty screens, intro captions, about 40 opening dialogue lines, pause menu, character, quest and map panels. Not seen: item and creature tooltips, crafting, shops, bosses, later quests, sandbox and creative modes. The translation is machine-assisted and has not been read by a native speaker. Works together with the trainer.",
          "summary_vi": "Gói Việt hóa đặt tiếng Việt vào chỗ của tiếng Trung (zh-CN) trong game: khoảng 8.830 đoạn chữ (86.000 từ: menu, vật phẩm, sinh vật, nhiệm vụ và toàn bộ hội thoại cốt truyện) trong 5 tệp json. Không sửa Crashlands.exe và data.win; khi đã cài, tiếng Trung sẽ không còn. Trong game vào Settings > Interface > Language rồi bấm mũi tên phải một lần để tới Tiếng Việt. Đã xem trực tiếp (trên bản sao): menu chính, cài đặt, màn chọn chế độ và độ khó, phụ đề mở đầu, khoảng 40 câu hội thoại đầu game, menu tạm dừng, bảng nhân vật, nhiệm vụ và bản đồ. Chưa xem: mô tả vật phẩm và sinh vật, chế tạo, cửa hàng, boss, nhiệm vụ về sau, chế độ sandbox và creative. Bản dịch có hỗ trợ máy, chưa có người Việt bản ngữ đọc lại. Dùng chung được với trainer."
        }
      },
      {
        "id": "guacamelee-2",
        "title": "Guacamelee! 2",
        "version": "v1.0.0",
        "engine": "DrinkBox native C++ engine (x64, Direct3D 11)",
        "injection": "Native Proxy DLL (dinput8.dll) + MinHook + ImGui D3D11",
        "thumbnail": "assets/thumbnails/guacamelee2.jpg",
        "downloadUrl": "https://github.com/drak905/Drake-Trainer/raw/main/packages/Guacamelee2-Trainer-v1.zip",
        "repoFolder": "trainers/36.Guacamelee-2",
        "hasTranslation": true,
        "translationName": "Vietnamese v1.0.0",
        "tags": [
          "Metroidvania",
          "Brawler",
          "Native C++",
          "ImGui Overlay",
          "In-Game Menu",
          "Has Translation"
        ],
        "description": "Portable in-game trainer for Guacamelee! 2 (Epic Games build of 2023-07-07, Game64.exe, 64-bit, Direct3D 11): a small dinput8.dll proxy next to Game64.exe with an in-game menu (F12 or Insert) and one F-key per feature. No game file is changed, and all features start OFF. NOT TESTED IN THE GAME: the game only runs when the Epic Games launcher passes it a login code, and the trainer was published without that test, so every key and the menu are untested. What was checked without a running level: all addresses and console flags were found in the running game process (14 of 14), the 4 hooks install without a crash, and 7 unit tests drove the speed, one-hit-kill and spend code with fake data. START THE GAME FROM THE EPIC GAMES LAUNCHER (a direct start quits after about a second); if the first start shows a black window, add the launch argument -window. Guacamelee! 2 has no inventory, so 'unlimited items' is unlimited money plus infinite stamina plus infinite Intenso. Cheats can still unlock achievements and post leaderboard scores, so use it offline and at your own risk. Works together with the Vietnamese pack.",
        "description_vi": "Trainer chạy ngay trong game cho Guacamelee! 2 (bản Epic Games ngày 2023-07-07, Game64.exe, 64-bit, Direct3D 11): một tệp dinput8.dll nhỏ đặt cạnh Game64.exe, có menu trong game (F12 hoặc Insert) và mỗi tính năng một phím F. Không sửa file game nào, mọi tính năng mặc định TẮT. CHƯA THỬ TRONG GAME: game chỉ chạy khi Epic Games launcher đưa cho nó mã đăng nhập, và trainer được phát hành khi chưa có bài thử đó, nên mọi phím và menu đều chưa được thử. Đã kiểm tra khi chưa vào màn chơi: tìm đủ địa chỉ và cờ điều khiển trong tiến trình game (14/14), 4 hook cài được không lỗi, và 7 bài test đơn vị chạy mã tốc độ, hạ gục một đòn và trừ tiền với dữ liệu giả. HÃY MỞ GAME TỪ EPIC GAMES LAUNCHER (chạy thẳng file exe thì game thoát sau khoảng một giây); nếu lần mở đầu chỉ hiện cửa sổ đen, hãy thêm tham số khởi động -window. Guacamelee! 2 không có túi đồ, nên 'vật phẩm vô hạn' được thay bằng tiền vô hạn cùng thể lực vô hạn và Intenso vô hạn. Gian lận vẫn có thể mở thành tựu và đẩy điểm lên bảng xếp hạng, nên hãy dùng offline và tự chịu rủi ro. Dùng chung được với gói Việt hóa.",
        "features": [
          "In-game menu (F12 / Insert, not tested in the game)",
          "God Mode (F1, not tested in the game)",
          "Infinite Stamina (F2, not tested in the game)",
          "Add Gold +10,000 (F3, not tested in the game)",
          "Unlimited Money (F4, not tested in the game)",
          "Unlimited Jump (F5, not tested in the game)",
          "Move Speed x2 (F6 / F9, not tested in the game)",
          "Show Whole Map (F7, not tested in the game)",
          "One-Hit Kill (F8, off by default, not tested in the game)",
          "Infinite Intenso (F10, not tested in the game)",
          "Add Platinum +1,000 (F11, not tested in the game)"
        ],
        "features_vi": [
          "Menu trong game (F12 / Insert, chưa thử trong game)",
          "Bất tử (F1, chưa thử trong game)",
          "Thể lực vô hạn (F2, chưa thử trong game)",
          "Thêm Gold +10.000 (F3, chưa thử trong game)",
          "Tiền vô hạn (F4, chưa thử trong game)",
          "Nhảy vô hạn (F5, chưa thử trong game)",
          "Tốc độ di chuyển x2 (F6 / F9, chưa thử trong game)",
          "Hiện toàn bộ bản đồ (F7, chưa thử trong game)",
          "Hạ gục một đòn (F8, mặc định tắt, chưa thử trong game)",
          "Intenso vô hạn (F10, chưa thử trong game)",
          "Thêm Platinum +1.000 (F11, chưa thử trong game)"
        ],
        "hotkeys": [
          {
            "key": "F12",
            "effect": "Open / close the in-game trainer menu (Insert does the same; the mouse works while it is open). Not tested in the game.",
            "effect_vi": "Mở / đóng menu trainer trong game (phím Insert cũng được; dùng chuột được khi menu mở). Chưa thử trong game."
          },
          {
            "key": "F1",
            "effect": "God Mode: players take no damage (the game's own invincibility flag). Not tested in the game.",
            "effect_vi": "Bất tử: người chơi không nhận sát thương (cờ bất tử của chính game). Chưa thử trong game."
          },
          {
            "key": "F2",
            "effect": "Infinite Stamina: attacks cost nothing. Not tested in the game.",
            "effect_vi": "Thể lực vô hạn: tấn công không tốn thể lực. Chưa thử trong game."
          },
          {
            "key": "F3",
            "effect": "Add Gold: +10,000 each press (the game caps gold at 99,999). Not tested in the game.",
            "effect_vi": "Thêm Gold: +10.000 mỗi lần bấm (game giới hạn Gold ở 99.999). Chưa thử trong game."
          },
          {
            "key": "F4",
            "effect": "Unlimited Money: spending is blocked and gold is kept at the cap. Not tested in the game.",
            "effect_vi": "Tiền vô hạn: không bị trừ tiền và Gold luôn ở mức tối đa. Chưa thử trong game."
          },
          {
            "key": "F5",
            "effect": "Unlimited Jump: infinite air jumps (uses the game's debug fly flag; it may change flying in other ways). Not tested in the game.",
            "effect_vi": "Nhảy vô hạn: nhảy trên không không giới hạn (dùng cờ bay gỡ lỗi của game; có thể đổi cách bay ở chỗ khác). Chưa thử trong game."
          },
          {
            "key": "F6",
            "effect": "Move Speed x2 for the players. Not tested in the game.",
            "effect_vi": "Tốc độ di chuyển x2 cho người chơi. Chưa thử trong game."
          },
          {
            "key": "F7",
            "effect": "Show the whole map (uses the game's own reveal routine; switching off restores the map of the current level). Not tested in the game.",
            "effect_vi": "Hiện toàn bộ bản đồ (dùng hàm hiện bản đồ của chính game; tắt đi sẽ trả lại bản đồ của màn hiện tại). Chưa thử trong game."
          },
          {
            "key": "F8",
            "effect": "One-Hit Kill: enemies that take damage die. Off by default. Based on code reading only; the damage layout was never run. Not tested in the game.",
            "effect_vi": "Hạ gục một đòn: kẻ địch trúng đòn là chết. Mặc định tắt. Chỉ dựa trên đọc mã; chưa từng chạy thật. Chưa thử trong game."
          },
          {
            "key": "F9",
            "effect": "Cycle the speed factor x2 / x3 / x4 for F6. Not tested in the game.",
            "effect_vi": "Đổi hệ số tốc độ x2 / x3 / x4 cho F6. Chưa thử trong game."
          },
          {
            "key": "F10",
            "effect": "Infinite Intenso: keeps the Intenso bar full (about once a second). Not tested in the game.",
            "effect_vi": "Intenso vô hạn: giữ thanh Intenso luôn đầy (khoảng mỗi giây một lần). Chưa thử trong game."
          },
          {
            "key": "F11",
            "effect": "Add Platinum: +1,000 each press (capped at 99,999). Not tested in the game.",
            "effect_vi": "Thêm Platinum: +1.000 mỗi lần bấm (giới hạn 99.999). Chưa thử trong game."
          }
        ],
        "steamUrl": "https://store.steampowered.com/app/534550",
        "gameBuild": "Epic build of 2023-07-07 (Game64.exe 7,563,776 bytes, 64-bit, Direct3D 11). Vanilla exe and the Vietnamese-pack exe are accepted",
        "gameBuild_vi": "Bản Epic ngày 2023-07-07 (Game64.exe 7.563.776 byte, 64-bit, Direct3D 11). Chấp nhận exe gốc và exe của gói Việt hóa",
        "tested": "Not tested in the game: every key (F1 to F11) and the menu (F12 / Insert). The game quits without an Epic login code, so it was never started with the trainer. Checked without a running level: 14 of 14 addresses and console flags found in the running game process (vanilla exe and Vietnamese-pack exe), 4 hooks install without a crash, 7 unit tests with fake data (3 flag write / read / restore, currency array, one-hit-kill, speed and spend detours), package install / re-install / uninstall by hash on a throw-away folder. Risks not checked: damage layout (one-hit kill), side effects of the debug fly flag (unlimited jump), Intenso meter index, map restore after leaving a level, co-op players 2 to 4, Platinum in a shop, bosses with one-hit kill, the menu drawing on a real PC.",
        "tested_vi": "Chưa thử trong game: mọi phím (F1 đến F11) và menu (F12 / Insert). Game thoát nếu không có mã đăng nhập Epic, nên chưa bao giờ mở game cùng trainer. Đã kiểm tra khi chưa vào màn chơi: tìm đủ 14/14 địa chỉ và cờ điều khiển trong tiến trình game (exe gốc và exe của gói Việt hóa), 4 hook cài được không lỗi, 7 bài test đơn vị với dữ liệu giả (3 cờ ghi / đọc / khôi phục, mảng tiền, hạ gục một đòn, hàm tốc độ và trừ tiền), cài / cài lại / gỡ gói bằng hash trên thư mục thử. Rủi ro chưa kiểm: cấu trúc sát thương (hạ gục một đòn), tác dụng phụ của cờ bay gỡ lỗi (nhảy vô hạn), chỉ số thanh Intenso, trả lại bản đồ khi rời màn, co-op người chơi 2 đến 4, Platinum trong cửa hàng, trùm với hạ gục một đòn, menu hiển thị trên máy thật.",
        "warnings": [
          "START THE GAME FROM THE EPIC GAMES LAUNCHER: a direct start of Game64.exe quits after about a second. If the first start shows a black window, add the launch argument -window (Epic launcher > Settings > Guacamelee! 2 > Additional Command Line Arguments).",
          "Everything here is NOT TESTED IN THE GAME. If a key does nothing, send GuacTrainer.log from the game folder (it lists what the trainer found).",
          "Offline play only. Cheats can still unlock achievements and post leaderboard scores. The save folder is Documents\\Guacamelee2_EGS: back it up first.",
          "The trainer is an unsigned dinput8.dll proxy, so antivirus may flag it. Keys can be changed in GuacTrainer.ini."
        ],
        "warnings_vi": [
          "HÃY MỞ GAME TỪ EPIC GAMES LAUNCHER: chạy thẳng Game64.exe thì game thoát sau khoảng một giây. Nếu lần mở đầu chỉ hiện cửa sổ đen, hãy thêm tham số khởi động -window (Epic launcher > Settings > Guacamelee! 2 > Additional Command Line Arguments).",
          "Mọi thứ ở đây đều CHƯA THỬ TRONG GAME. Nếu phím không có tác dụng, hãy gửi GuacTrainer.log trong thư mục game (nó ghi lại những gì trainer tìm được).",
          "Chỉ chơi offline. Gian lận vẫn có thể mở thành tựu và đẩy điểm lên bảng xếp hạng. Thư mục lưu là Documents\\Guacamelee2_EGS: hãy sao lưu trước.",
          "Trainer là proxy dinput8.dll chưa ký nên phần mềm diệt virus có thể báo. Có thể đổi phím trong GuacTrainer.ini."
        ],
        "install": [
          "Download the ZIP and extract it anywhere (keep all files together).",
          "Close the game.",
          "Double-click Install.bat. It finds the game folder by itself (or asks for the folder that contains Game64.exe), checks the SHA-256 of Game64.exe and copies dinput8.dll and GuacTrainer.ini. The plain Epic build and the Vietnamese-pack exe are accepted; any other build is refused.",
          "Start the game from the Epic Games launcher. If the first start shows a black window, add the launch argument -window.",
          "Press F12 or Insert for the menu. All features start OFF. Every key is not tested in the game."
        ],
        "install_vi": [
          "Tải tệp ZIP và giải nén ở bất kỳ đâu (giữ các tệp cùng nhau).",
          "Tắt game.",
          "Nhấp đúp Install.bat. Nó tự tìm thư mục game (hoặc hỏi thư mục chứa Game64.exe), kiểm tra SHA-256 của Game64.exe rồi chép dinput8.dll và GuacTrainer.ini. Bản Epic gốc và exe của gói Việt hóa đều được chấp nhận; bản khác bị từ chối.",
          "Mở game từ Epic Games launcher. Nếu lần mở đầu chỉ hiện cửa sổ đen, hãy thêm tham số khởi động -window.",
          "Nhấn F12 hoặc Insert để mở menu. Mọi tính năng mặc định TẮT. Mọi phím đều chưa thử trong game."
        ],
        "uninstall": "Double-click Uninstall.bat: it removes only dinput8.dll, GuacTrainer.ini and GuacTrainer.log. No game file was changed, so nothing else needs restoring. Saves are never touched.",
        "uninstall_vi": "Nhấp đúp Uninstall.bat: nó chỉ xóa dinput8.dll, GuacTrainer.ini và GuacTrainer.log. Không có file game nào bị sửa nên không cần khôi phục gì thêm. Bản lưu không bao giờ bị đụng tới.",
        "pack": {
          "version": "v1.0.0",
          "url": "https://github.com/drak905/Drake-Trainer/raw/main/packages/Guacamelee2-Vietnamese-v1.zip",
          "summary": "Adds Tiếng Việt as the 10th entry of Options > Language, so no language is removed (it uses the game's empty ChineseTraditional slot). About 3,190 unique game texts (menus, dialogue, side quests, upgrades, trophies, tutorials, credits) are translated and the Vietnamese letters are added to the game's fonts. Only Game64.exe and misc.dat are changed: the installer checks their SHA-256, keeps the originals in VietnamesePatch_backup, and Uninstall.bat (or Epic's Verify) puts them back. In the game open Options > Language > Tiếng Việt and confirm with Yes. Start the game from the Epic Games launcher (it quits without the Epic login); if the first start shows a black window, add the launch argument -window. NOT SEEN IN THE GAME: no screen has been seen with this pack, because the game was never started. The language list, menus, dialogue, HUD, shops, map, credits, text fit in the boxes and the look of the new letters in the small fonts are all unchecked, and English text baked into pictures in resources.dat would stay English. Checked offline by hash: the rebuilt files, install, re-install and uninstall on a throw-away folder, and the 23 language files keep their rows. The translation is machine-assisted and has not been read by a native speaker. Works together with the trainer.",
          "summary_vi": "Gói thêm Tiếng Việt làm mục thứ 10 của Options > Language, nên không ngôn ngữ nào bị mất (gói dùng ô ChineseTraditional còn trống của game). Khoảng 3.190 đoạn chữ riêng biệt (menu, hội thoại, nhiệm vụ phụ, nâng cấp, cúp, hướng dẫn, credits) được dịch và các chữ cái tiếng Việt được thêm vào font của game. Chỉ Game64.exe và misc.dat bị đổi: trình cài kiểm tra SHA-256 của chúng, giữ bản gốc trong VietnamesePatch_backup, và Uninstall.bat (hoặc Verify của Epic) trả chúng lại. Trong game vào Options > Language > Tiếng Việt rồi xác nhận bằng Yes. Hãy mở game từ Epic Games launcher (không có đăng nhập Epic thì game thoát); nếu lần mở đầu chỉ hiện cửa sổ đen, hãy thêm tham số khởi động -window. CHƯA XEM TRONG GAME: chưa thấy màn hình nào với gói này vì game chưa từng được mở. Danh sách ngôn ngữ, menu, hội thoại, HUD, cửa hàng, bản đồ, credits, độ vừa của chữ trong khung và hình dạng chữ mới ở font nhỏ đều chưa kiểm, và chữ tiếng Anh vẽ sẵn trong ảnh của resources.dat sẽ vẫn là tiếng Anh. Đã kiểm ngoài game bằng hash: các tệp dựng lại, cài, cài lại và gỡ trên thư mục thử, và 23 tệp ngôn ngữ giữ nguyên số dòng. Bản dịch có hỗ trợ máy, chưa có người Việt bản ngữ đọc lại. Dùng chung được với trainer."
        }
      },
      {
        "id": "down-in-bermuda",
        "title": "Down in Bermuda",
        "version": "v1.0.0",
        "engine": "Unity IL2CPP (D3D11, 6000.3.26f1)",
        "injection": "Native Proxy DLL (version.dll) + MinHook + ImGui D3D11 + il2cpp C API by name",
        "thumbnail": "assets/thumbnails/downinbermuda.jpg",
        "downloadUrl": "https://github.com/drak905/Drake-Trainer/raw/main/packages/DownInBermuda-Trainer-v1.zip",
        "repoFolder": "trainers/37.Down-in-Bermuda",
        "hasTranslation": true,
        "translationName": "Vietnamese v1.0.0",
        "tags": [
          "Puzzle",
          "Adventure",
          "Unity",
          "macOS",
          "Native C++",
          "ImGui Overlay",
          "In-Game Menu",
          "Has Translation"
        ],
        "description": "Portable in-game trainer for Down in Bermuda (Yak & Co, Epic Games build 1.8.5 [635], Unity 6000.3.26f1 IL2CPP, 64-bit, Direct3D 11): a small version.dll proxy next to DowninBermuda.exe with an in-game menu (F9 or Insert) and one F-key per feature. No game file is changed. It works through the game's own IL2CPP functions, found by name. Down in Bermuda is a puzzle game with no health, money or jump, so god mode, add money, unlimited money and unlimited jump do not exist here and are not faked. The trainer drives what the game has: islands, star map, star gates, keys, relics and time, plus item markers. START THE GAME FROM THE EPIC GAMES LAUNCHER (a direct start stays on the Epic login screen). Epic cloud saves sync trainer progress to your account, and the Progress keys can unlock Epic achievements. Back up your save first. Seen working in the real game: the menu in English and Vietnamese, the real key presses F1 to F9 and F11, time scale 2.00 and back, keys and map after F4 and F2, item markers, and read-backs of islands 10/10, keys 7/7, relics 30/30, maps 6/6 and star gate 0 (0 to 16). Works together with the Vietnamese pack. Also includes a native macOS Universal (arm64 + x86_64) port in macos/ (packages/DownInBermuda-Trainer-macOS-v1.zip) using GameAssembly.dylib LC_REEXPORT_DYLIB proxy + Dear ImGui Metal overlay.",
        "description_vi": "Trainer chạy ngay trong game cho Down in Bermuda (Yak & Co, bản Epic Games 1.8.5 [635], Unity 6000.3.26f1 IL2CPP, 64-bit, Direct3D 11): một tệp version.dll nhỏ đặt cạnh DowninBermuda.exe, có menu trong game (F9 hoặc Insert) và mỗi tính năng một phím F. Không sửa file game nào. Trainer dùng các hàm IL2CPP có sẵn của game, tìm theo tên. Down in Bermuda là game giải đố không có máu, tiền hay nhảy, nên bất tử, thêm tiền, tiền vô hạn và nhảy vô hạn không tồn tại ở đây và không được làm giả. Trainer điều khiển những gì game có: đảo, bản đồ sao, cổng sao, chìa khóa, di vật và thời gian, cùng đánh dấu vật phẩm. HÃY MỞ GAME TỪ EPIC GAMES LAUNCHER (chạy thẳng file exe thì game dừng ở màn đăng nhập Epic). Lưu đám mây của Epic đồng bộ tiến trình do trainer tạo lên tài khoản của bạn, và các phím Progress có thể mở thành tựu Epic. Hãy sao lưu save trước. Đã thấy chạy trong game thật: menu tiếng Anh và tiếng Việt, các phím thật F1 đến F9 và F11, time scale 2.00 rồi về lại, chìa khóa và bản đồ sau F4 và F2, đánh dấu vật phẩm, và đọc lại đảo 10/10, chìa 7/7, di vật 30/30, bản đồ 6/6 và cổng sao 0 (0 lên 16). Dùng chung được với gói Việt hóa. Hỗ trợ thêm bản macOS Universal (arm64 + x86_64) tại thư mục macos/ (packages/DownInBermuda-Trainer-macOS-v1.zip) dùng proxy GameAssembly.dylib + Dear ImGui Metal.",
        "features": [
          "In-game menu (F9 / Insert)",
          "Unlock all islands (F1)",
          "Reveal star map (F2)",
          "Fill star gates (F3)",
          "All keys (F4)",
          "All relics (F5)",
          "Time x2 (F6)",
          "Item markers on stars, relics, keys, maps and memories (F7)",
          "Gate debug skip (F8)",
          "English / Tiếng Việt menu (F11), diagnostics log (F12)",
          "No god mode, money or jump: they do not exist in this puzzle game"
        ],
        "features_vi": [
          "Menu trong game (F9 / Insert)",
          "Mở khóa mọi đảo (F1)",
          "Hiện bản đồ sao (F2)",
          "Làm đầy cổng sao (F3)",
          "Đủ chìa khóa (F4)",
          "Đủ di vật (F5)",
          "Thời gian x2 (F6)",
          "Đánh dấu sao, di vật, chìa, bản đồ và ký ức (F7)",
          "Bỏ qua kiểm tra cổng (F8)",
          "Menu English / Tiếng Việt (F11), log chẩn đoán (F12)",
          "Không có bất tử, tiền hay nhảy: game giải đố này không có những thứ đó"
        ],
        "hotkeys": [
          {
            "key": "F9",
            "effect": "Open / close the in-game trainer menu (Insert does the same; Insert was not pressed in the game, it shares the F9 code path). Seen working in the game.",
            "effect_vi": "Mở / đóng menu trainer trong game (phím Insert cũng được; Insert chưa được bấm thật trong game, nó dùng chung mã với F9). Đã thấy chạy trong game."
          },
          {
            "key": "F1",
            "effect": "Unlock all islands (the game's own SetWorldUnlocked for the 10 world entries). Read back as islands 10/10 in the game; the overworld picture itself was not seen to change.",
            "effect_vi": "Mở khóa mọi đảo (hàm SetWorldUnlocked của chính game cho 10 mục thế giới). Đã đọc lại thấy đảo 10/10 trong game; hình bản đồ thế giới chưa thấy thay đổi."
          },
          {
            "key": "F2",
            "effect": "Reveal the star map: every map of every island is marked as collected, and the map button appears on the pause screen. Seen working in the game.",
            "effect_vi": "Hiện bản đồ sao: mọi bản đồ của mọi đảo được đánh dấu đã nhặt, và nút bản đồ hiện ra ở màn tạm dừng. Đã thấy chạy trong game."
          },
          {
            "key": "F3",
            "effect": "Fill star gates: sets the stars of every star gate on the island you are on to the number it needs. Read back (gate 0 from 0 to 16); the gate's star lights were not seen.",
            "effect_vi": "Làm đầy cổng sao: đặt số sao của mọi cổng sao trên đảo bạn đang ở bằng số nó cần. Đã đọc lại (cổng 0 từ 0 lên 16); đèn sao của cổng chưa được nhìn thấy."
          },
          {
            "key": "F4",
            "effect": "All keys: collects every key type (1 to 7) and sets every island's key count to its total. Seen working in the game (grey key slots turn coloured on the pause screen).",
            "effect_vi": "Đủ chìa khóa: nhặt mọi loại chìa (1 đến 7) và đặt số chìa của mọi đảo bằng tổng. Đã thấy chạy trong game (ô chìa xám chuyển màu ở màn tạm dừng)."
          },
          {
            "key": "F5",
            "effect": "All relics: sets every island's relic count to its total (30 relics). Read back as 30/30; whether each relic object shows as collected after a reload was not checked.",
            "effect_vi": "Đủ di vật: đặt số di vật của mọi đảo bằng tổng (30 di vật). Đã đọc lại thấy 30/30; chưa kiểm xem từng vật thể di vật có hiện là đã nhặt sau khi tải lại hay không."
          },
          {
            "key": "F6",
            "effect": "Time x2 (toggle): doubles the game's time scale, back to 1 when off. Paused (0) is left alone. Seen working in the game (time scale 2.00, then 1.00).",
            "effect_vi": "Thời gian x2 (bật / tắt): nhân đôi tốc độ thời gian của game, tắt thì về 1. Khi tạm dừng (0) không đổi. Đã thấy chạy trong game (time scale 2.00, rồi 1.00)."
          },
          {
            "key": "F7",
            "effect": "Item markers (toggle): a ring and a letter on every uncollected star, relic, key, map and memory; off-screen items are pinned to the screen edge. Seen working in the game (the rings sit on the game's own glowing items).",
            "effect_vi": "Đánh dấu vật phẩm (bật / tắt): vòng tròn và một chữ cái trên mọi sao, di vật, chìa, bản đồ và ký ức chưa nhặt; vật ngoài màn hình được ghim vào mép màn hình. Đã thấy chạy trong game (vòng nằm đúng trên các vật phát sáng của chính game)."
          },
          {
            "key": "F8",
            "effect": "Gate debug skip (toggle): turns on the game's own DebugSkipUnlockCheck flag on every star gate. The toggle is logged; its effect on a gate was not seen.",
            "effect_vi": "Bỏ qua kiểm tra cổng (bật / tắt): bật cờ DebugSkipUnlockCheck có sẵn của game trên mọi cổng sao. Việc bật / tắt có ghi log; tác dụng lên một cổng chưa được nhìn thấy."
          },
          {
            "key": "F11",
            "effect": "Menu language: English <-> Tieng Viet. Seen working in the game.",
            "effect_vi": "Ngôn ngữ menu: English <-> Tiếng Việt. Đã thấy chạy trong game."
          },
          {
            "key": "F12",
            "effect": "Diagnostics: writes the game state to bermuda_trainer.log. Not pressed as a real key in the game (it ran through the command file).",
            "effect_vi": "Chẩn đoán: ghi trạng thái game vào bermuda_trainer.log. Chưa được bấm thật bằng phím trong game (đã chạy qua tệp lệnh)."
          }
        ],
        "store": "Epic Games",
        "steamUrl": "https://store.steampowered.com/app/1107300",
        "gameBuild": "Epic build 1.8.5 [635] (Unity 6000.3.26f1 IL2CPP, x64, Direct3D 11); GameAssembly.dll SHA-256 04CC5F6E...A418",
        "gameBuild_vi": "Bản Epic 1.8.5 [635] (Unity 6000.3.26f1 IL2CPP, x64, Direct3D 11); GameAssembly.dll SHA-256 04CC5F6E...A418",
        "tested": "Tested in the real game (Epic build 1.8.5 [635], started through the Epic launcher): menu in English and Vietnamese, real key presses F1 to F9 and F11, time scale 2.00 and back to 1.00, keys and map button on the pause screen after F4 and F2, item markers on the game's own star-map glows, read-backs of islands 10/10, keys 7/7, relics 30/30, maps 6/6 and star gate 0 from 0 to 16, and running together with the Vietnamese pack. No achievement alert was seen (that does not prove none unlocked). NOT seen: the overworld picture after F1, the star gate lights after F3, the effect of F8 on a gate. NOT pressed as a real key: F12 (ran through the command file) and Insert (shares the F9 code path). Not tested: controller-only play with the menu open, exclusive fullscreen (tested windowed at 1280x720), Steam or other builds, Direct3D 12 or Vulkan (the game used Direct3D 11). Crashes during development: a start-up crash when the il2cpp API was called too early (the loader now waits for d3d11.dll and 6 seconds; it did not come back in 6 real-folder starts), and one crash about 1 second after switching item markers on in the first marker code (replaced; no crash since).",
        "tested_vi": "Đã thử trong game thật (bản Epic 1.8.5 [635], mở qua Epic launcher): menu tiếng Anh và tiếng Việt, các phím thật F1 đến F9 và F11, time scale 2.00 rồi về 1.00, chìa khóa và nút bản đồ ở màn tạm dừng sau F4 và F2, dấu vật phẩm nằm đúng trên các vệt sáng của chính game trên bản đồ sao, đọc lại đảo 10/10, chìa 7/7, di vật 30/30, bản đồ 6/6 và cổng sao 0 từ 0 lên 16, và chạy cùng gói Việt hóa. Không thấy thông báo thành tựu nào (điều đó không chứng minh là không có thành tựu nào được mở). CHƯA thấy: hình bản đồ thế giới sau F1, đèn sao của cổng sau F3, tác dụng của F8 lên một cổng. CHƯA bấm thật bằng phím: F12 (đã chạy qua tệp lệnh) và Insert (dùng chung mã với F9). Chưa thử: chơi chỉ bằng tay cầm khi menu mở, toàn màn hình độc quyền (đã thử chế độ cửa sổ 1280x720), bản Steam hoặc bản khác, Direct3D 12 hoặc Vulkan (game dùng Direct3D 11). Lỗi sập trong lúc phát triển: một lần sập khi khởi động do gọi API il2cpp quá sớm (loader nay chờ d3d11.dll và 6 giây; không lặp lại trong 6 lần mở ở thư mục thật), và một lần sập khoảng 1 giây sau khi bật dấu vật phẩm ở mã dấu đầu tiên (đã thay; từ đó không sập nữa).",
        "warnings": [
          "START THE GAME FROM THE EPIC GAMES LAUNCHER: a direct start of DowninBermuda.exe stays on the Epic login screen. The trainer never bypasses the login.",
          "Epic cloud saves sync with your account. Progress made with the trainer (islands, keys, maps) was uploaded to the cloud slot during testing and came back at the next launch. Restoring local save files does not undo it. To undo it, use the game's own Reset progress and quit the game normally.",
          "The Progress keys (F1 to F5) can unlock Epic achievements on your account, and the trainer cannot take an achievement back. They also write into the current save slot, so back up %USERPROFILE%\\AppData\\LocalLow\\Yak and Co\\Down in Bermuda first.",
          "This game has no god mode, money or jump, so none are offered. The trainer works only inside a running game with a save loaded. Antivirus may flag any version.dll proxy; the full source is in the package."
        ],
        "warnings_vi": [
          "HÃY MỞ GAME TỪ EPIC GAMES LAUNCHER: chạy thẳng DowninBermuda.exe thì game dừng ở màn đăng nhập Epic. Trainer không bao giờ vượt qua bước đăng nhập.",
          "Lưu đám mây của Epic đồng bộ với tài khoản của bạn. Tiến trình tạo bằng trainer (đảo, chìa khóa, bản đồ) đã được tải lên ô lưu đám mây trong lúc thử và quay lại ở lần mở sau. Khôi phục file save trên máy không hoàn tác được điều đó. Muốn hoàn tác, hãy dùng chức năng Reset progress của chính game và thoát game bình thường.",
          "Các phím Progress (F1 đến F5) có thể mở thành tựu Epic trên tài khoản của bạn, và trainer không thể thu hồi thành tựu. Chúng cũng ghi vào ô lưu hiện tại, nên hãy sao lưu %USERPROFILE%\\AppData\\LocalLow\\Yak and Co\\Down in Bermuda trước.",
          "Game này không có bất tử, tiền hay nhảy nên trainer không cung cấp chúng. Trainer chỉ chạy trong game đang mở với một save đã tải. Phần mềm diệt virus có thể báo mọi proxy version.dll; có đủ mã nguồn trong gói."
        ],
        "install": [
          "Download the ZIP and extract it anywhere (keep all files together).",
          "Close the game.",
          "Double-click Install.bat. It finds the game folder by itself (Epic data, Steam libraries or common folders; or it asks for the folder that contains DowninBermuda.exe) and copies version.dll, verified by SHA-256. A GameAssembly.dll that differs from the tested build only gives a warning.",
          "Start the game from the Epic Games launcher and open a save slot.",
          "Press F9 (or Insert) for the menu. Back up your save first (see the warnings)."
        ],
        "install_vi": [
          "Tải tệp ZIP và giải nén ở bất kỳ đâu (giữ các tệp cùng nhau).",
          "Tắt game.",
          "Nhấp đúp Install.bat. Nó tự tìm thư mục game (dữ liệu Epic, thư viện Steam hoặc các thư mục thường gặp; hoặc hỏi thư mục chứa DowninBermuda.exe) và chép version.dll, có kiểm tra SHA-256. GameAssembly.dll khác bản đã thử chỉ gây ra một cảnh báo.",
          "Mở game từ Epic Games launcher và vào một ô lưu.",
          "Nhấn F9 (hoặc Insert) để mở menu. Hãy sao lưu save trước (xem phần cảnh báo)."
        ],
        "uninstall": "Close the game and double-click Uninstall.bat: it removes only what the install manifest lists (our version.dll, restoring a foreign version.dll.orig if there was one) and the trainer's own log and settings files. Saves are never touched.",
        "uninstall_vi": "Tắt game rồi nhấp đúp Uninstall.bat: nó chỉ xóa những gì danh sách cài đặt ghi (version.dll của trainer, và trả lại version.dll.orig của mod khác nếu có) cùng tệp log và cài đặt của trainer. Bản lưu không bao giờ bị đụng tới.",
        "pack": {
          "version": "v1.0.0",
          "url": "https://github.com/drak905/Drake-Trainer/raw/main/packages/DownInBermuda-Vietnamese-v1.zip",
          "summary": "Puts Tiếng Việt in the place of the game's Français (Canada) language. In the game open Options (the gear icon on the main menu) > Language and choose Tiếng Việt (the row after français (France)). All 400 texts of the game's own text database are translated (menus, options, controls, credits, achievements, island names, story dialogue, error messages); names such as Milton, Quack and Kraken stay English. While Vietnamese is on, the game's own NotoSansCJK font replaces Futura, which has no Vietnamese tone marks. No game file is changed: the pack is a winmm.dll proxy plus one data file, and Uninstall.bat brings back Français (Canada). Start the game from the Epic Games launcher. Seen in the real game: Options, Controls, Credits, Achievements, the title screen and the first dialogue lines with tone marks, and the choice kept after a restart. NOT seen: the pause menu, star map text, most story dialogue, Kraken, pirate and turtle lines, the save-slot screen, error and cloud-conflict dialogs, long-line fit in speech bubbles, gamepad, other resolutions, fullscreen and the Steam build. The translation is machine-assisted and has not been read by a native speaker. Epic cloud sync can carry the language setting to your account. Antivirus may flag any winmm.dll proxy. Works together with the trainer (it uses version.dll), in any install order. macOS Universal port available via packages/DownInBermuda-Vietnamese-macOS-v1.zip (UnityPlayer.dylib proxy, coexists with macOS Trainer).",
          "summary_vi": "Gói đặt Tiếng Việt vào chỗ của ngôn ngữ Français (Canada) trong game. Trong game vào Options (biểu tượng bánh răng ở menu chính) > Language rồi chọn Tiếng Việt (dòng sau français (France)). Cả 400 đoạn chữ trong cơ sở dữ liệu chữ của game được dịch (menu, tùy chọn, điều khiển, credits, thành tựu, tên đảo, hội thoại cốt truyện, thông báo lỗi); tên như Milton, Quack và Kraken giữ tiếng Anh. Khi bật tiếng Việt, font NotoSansCJK có sẵn của game thay cho Futura vì Futura không có dấu thanh tiếng Việt. Không sửa file game nào: gói là một proxy winmm.dll cộng một tệp dữ liệu, và Uninstall.bat trả lại Français (Canada). Hãy mở game từ Epic Games launcher. Đã thấy trong game thật: Options, Controls, Credits, Achievements, màn hình tiêu đề và những dòng hội thoại đầu tiên có dấu thanh, và lựa chọn được giữ sau khi khởi động lại. CHƯA thấy: menu tạm dừng, chữ trên bản đồ sao, phần lớn hội thoại cốt truyện, lời thoại của Kraken, hải tặc và rùa, màn chọn ô lưu, hộp thoại lỗi và xung đột lưu đám mây, độ vừa của dòng dài trong bong bóng thoại, tay cầm, độ phân giải khác, toàn màn hình và bản Steam. Bản dịch có hỗ trợ máy, chưa có người Việt bản ngữ đọc lại. Đồng bộ đám mây của Epic có thể đưa thiết lập ngôn ngữ lên tài khoản của bạn. Phần mềm diệt virus có thể báo mọi proxy winmm.dll. Dùng chung được với trainer (trainer dùng version.dll), cài theo thứ tự nào cũng được. Có sẵn bản macOS Universal tại packages/DownInBermuda-Vietnamese-macOS-v1.zip (proxy UnityPlayer.dylib, dùng chung với Trainer macOS)."
        }
      },
      {
        "id": "moonlighter",
        "title": "Moonlighter",
        "version": "v1.0.0",
        "engine": "Unity 2019.2 Mono",
        "injection": "BepInEx 5.4.23.3 + Harmony (winhttp.dll)",
        "thumbnail": "assets/thumbnails/moonlighter.jpg",
        "downloadUrl": "https://github.com/drak905/Drake-Trainer/raw/main/packages/Moonlighter-Trainer-v1.zip",
        "repoFolder": "trainers/38.Moonlighter",
        "hasTranslation": true,
        "translationName": "Vietnamese v1.0.0",
        "tags": [
          "Roguelike",
          "Action",
          "Adventure",
          "Unity",
          "BepInEx",
          "In-Game Menu",
          "Has Translation"
        ],
        "description": "Portable in-game trainer for Moonlighter (11 bit studios, GOG build 1.14.37.14, Unity 2019.2.7f2 Mono, single-player): a BepInEx 5 + Harmony plugin (MoonlighterTrainer.dll) with a menu on the left of the screen (F9 hides it) and one F-key per feature. No game file is changed, and GOG Galaxy is not needed to start the game. The installer checks Moonlighter.exe and Assembly-CSharp.dll by SHA-256 and refuses any other build. The game has no jump, so F4 is a roll without cooldown plus no hole fall. God mode uses the game's own god mode and FLIES; Gold, potions and items go into your normal save, and gold of 5,000 / 50,000 / 100,000 / 1,000,000 unlocks the gold achievements in the save. The game's debug panel is never turned on. Seen working in a scratch copy of the game with the real F-keys: god mode against the game's damage method, +100,000 gold, unlimited gold, roll and fall skip, speed value, automap, heal, potions, give item, teleport and the menu in English and Vietnamese. Works together with the Vietnamese pack (they share one BepInEx loader).",
        "description_vi": "Trainer chạy ngay trong game cho Moonlighter (11 bit studios, bản GOG 1.14.37.14, Unity 2019.2.7f2 Mono, chơi một người): plugin BepInEx 5 + Harmony (MoonlighterTrainer.dll) có menu ở bên trái màn hình (F9 để ẩn) và mỗi tính năng một phím F. Không sửa file game nào, và không cần GOG Galaxy để mở game. Trình cài kiểm tra Moonlighter.exe và Assembly-CSharp.dll bằng SHA-256 và từ chối mọi bản khác. Game không có nút nhảy, nên F4 là lăn không hồi chiêu cộng không rơi hố. Bất tử dùng chế độ bất tử có sẵn của game và BAY; vàng, thuốc và vật phẩm đi vào save thường của bạn, và vàng đạt 5.000 / 50.000 / 100.000 / 1.000.000 sẽ mở các thành tựu vàng trong save. Bảng debug của game không bao giờ được bật. Đã thấy chạy trong một bản sao thử của game bằng phím F thật: bất tử trước hàm sát thương của game, +100.000 vàng, vàng vô hạn, lăn và bỏ qua rơi hố, giá trị tốc độ, tự mở bản đồ, hồi máu, thuốc, thêm vật phẩm, dịch chuyển và menu tiếng Anh và tiếng Việt. Dùng chung được với gói Việt hóa (cùng một bộ nạp BepInEx).",
        "features": [
          "In-game menu (F9)",
          "God Mode (F1, flies; GodModeStyle = block is the no-flying alternative)",
          "Add 100,000 Gold (F2)",
          "Unlimited Gold (F3)",
          "Roll without cooldown + no hole fall (F4, the game has no jump)",
          "2x Move Speed (F5)",
          "Automap: every room of the floor (F6)",
          "Full Heal (F7)",
          "Unlimited Potions (F8)",
          "Teleport to the floor end (F10)",
          "English / Tiếng Việt menu (F11), give an item stack (F12)"
        ],
        "features_vi": [
          "Menu trong game (F9)",
          "Bất tử (F1, bay; GodModeStyle = block là cách không bay)",
          "Cộng 100.000 vàng (F2)",
          "Vàng vô hạn (F3)",
          "Lăn không hồi chiêu + không rơi hố (F4, game không có nút nhảy)",
          "Tốc độ di chuyển x2 (F5)",
          "Tự mở bản đồ: mọi phòng của tầng (F6)",
          "Hồi đầy máu (F7)",
          "Thuốc vô hạn (F8)",
          "Dịch chuyển tới cuối tầng (F10)",
          "Menu English / Tiếng Việt (F11), thêm một chồng vật phẩm (F12)"
        ],
        "hotkeys": [
          {
            "key": "F9",
            "effect": "Hide / show the trainer menu (the menu is on the left of the screen and lists ON / OFF for every toggle). Seen working in the menus, the tutorial and a dungeon.",
            "effect_vi": "Ẩn / hiện menu trainer (menu nằm bên trái màn hình và hiện ON / OFF cho từng chức năng). Đã thấy chạy trong menu, màn hướng dẫn và hầm ngục."
          },
          {
            "key": "F1",
            "effect": "God mode (toggle): the game's own SetGodMode, so Will cannot be hurt and FLIES (holes and low obstacles do not stop him). Config GodModeStyle = block blocks damage with no flying instead. Seen: HP stayed 100/100 after two 30-damage hits through the game's damage method, and the flag was set again after the game's short-invincibility timer. NOT tested: flying through walls, boss rooms, real enemy hits, traps.",
            "effect_vi": "Bất tử (bật / tắt): dùng SetGodMode có sẵn của game, nên Will không bị thương và BAY (hố và vật cản thấp không cản được). Cấu hình GodModeStyle = block thì chỉ chặn sát thương, không bay. Đã thấy: HP giữ 100/100 sau hai lần nhận 30 sát thương qua hàm sát thương của game, và cờ được đặt lại sau bộ đếm bất tử ngắn của game. CHƯA thử: bay xuyên tường, phòng boss, đòn đánh thật của quái, bẫy."
          },
          {
            "key": "F2",
            "effect": "+100,000 gold (press; the amount is in the config). Seen: gold 200 to 100,200 on the HUD.",
            "effect_vi": "+100.000 vàng (bấm một lần; số lượng chỉnh trong cấu hình). Đã thấy: vàng 200 lên 100.200 trên HUD."
          },
          {
            "key": "F3",
            "effect": "Unlimited gold (toggle): spending gold is skipped at the game's one spend entry (all 19 game sites use it), the same for slime coins. Seen: a spend of 50 kept the gold with F3 on and took it with F3 off. NOT tested: a real shop buy.",
            "effect_vi": "Vàng vô hạn (bật / tắt): việc trừ vàng bị bỏ qua tại cổng chi tiêu duy nhất của game (cả 19 chỗ trong game dùng nó), tương tự với slime coin. Đã thấy: trừ 50 vàng vẫn giữ nguyên khi bật F3 và bị trừ khi tắt. CHƯA thử: một lần mua đồ thật ở cửa hàng."
          },
          {
            "key": "F4",
            "effect": "This game has NO jump. F4 (toggle) = the roll has no cooldown (roll again at once) and Will never falls into holes. Seen: roll ready again after two uses, and the fall call skipped (control: it falls with F4 off). NOT tested: walking into a real hole.",
            "effect_vi": "Game KHÔNG có nút nhảy. F4 (bật / tắt) = lăn không hồi chiêu (lăn lại ngay) và Will không bao giờ rơi xuống hố. Đã thấy: lăn sẵn sàng lại sau hai lần dùng, và lệnh rơi bị bỏ qua (đối chứng: tắt F4 thì rơi). CHƯA thử: đi vào một cái hố thật."
          },
          {
            "key": "F5",
            "effect": "Move speed x2 (toggle). Seen: the speed value 185 to 370 and back. The walking distance was not measured.",
            "effect_vi": "Tốc độ chạy x2 (bật / tắt). Đã thấy: giá trị tốc độ 185 lên 370 rồi về lại. Quãng đường đi thực tế chưa đo."
          },
          {
            "key": "F6",
            "effect": "Automap (toggle): the dungeon map shows every room with the game's own room icons (chests, enemies, portal); repeated every 8 seconds on a floor. Floor pickups have no icon in the game and are not shown. Seen: on a real 12-room floor 1 of 11 minimap rooms became 11 of 11. The tutorial floor has no minimap.",
            "effect_vi": "Tự mở bản đồ (bật / tắt): bản đồ hầm ngục hiện mọi phòng cùng biểu tượng phòng có sẵn của game (rương, quái, cổng); lặp lại mỗi 8 giây trên một tầng. Vật phẩm nằm dưới sàn không có biểu tượng trong game nên không hiện. Đã thấy: trên một tầng thật 12 phòng, 1 trên 11 phòng bản đồ nhỏ thành 11 trên 11. Tầng hướng dẫn không có bản đồ nhỏ."
          },
          {
            "key": "F7",
            "effect": "Full heal (press). Seen: HP 40 to 100.",
            "effect_vi": "Hồi đầy máu (bấm một lần). Đã thấy: HP 40 lên 100."
          },
          {
            "key": "F8",
            "effect": "Unlimited potions (toggle): the equipped potion stack is kept full; the first potion in the bag is equipped if none is. Selling, crafting and trading are never blocked. Seen: HP Potion IV kept at 5/5, and back to 5/5 within 1.5 seconds after the stack was set to 1. NOT tested: a real potion use.",
            "effect_vi": "Thuốc vô hạn (bật / tắt): chồng thuốc đang trang bị luôn đầy; nếu chưa trang bị thì thuốc đầu tiên trong túi được trang bị. Bán, chế tạo và trao đổi không bao giờ bị chặn. Đã thấy: HP Potion IV giữ 5/5, và về lại 5/5 trong vòng 1,5 giây sau khi chồng bị đặt về 1. CHƯA thử: dùng thuốc thật."
          },
          {
            "key": "F10",
            "effect": "Teleport to the end of the floor (press), only on a floor that has an exit or a boss door; on the tutorial floor it says so and does nothing. Seen on a real floor: position y -7.6 to 1551. NOT tested: the boss-door branch.",
            "effect_vi": "Dịch chuyển tới cuối tầng (bấm một lần), chỉ ở tầng có lối ra hoặc cửa boss; ở tầng hướng dẫn trainer báo không có và không làm gì. Đã thấy trên một tầng thật: tọa độ y -7,6 thành 1551. CHƯA thử: nhánh cửa boss."
          },
          {
            "key": "F11",
            "effect": "Menu language: English / Tiếng Việt, with all tone marks. Seen working.",
            "effect_vi": "Ngôn ngữ menu: English / Tiếng Việt, đủ dấu thanh. Đã thấy chạy."
          },
          {
            "key": "F12",
            "effect": "Give a full stack of one item (press; default HP Potion IV, the name is in the config). Seen: HP Potion IV x5 in the bag.",
            "effect_vi": "Thêm một chồng đầy của một vật phẩm (bấm một lần; mặc định HP Potion IV, tên chỉnh trong cấu hình). Đã thấy: HP Potion IV x5 trong túi."
          }
        ],
        "store": "GOG",
        "steamUrl": "https://store.steampowered.com/app/606150",
        "gameBuild": "GOG build 1.14.37.14 (Unity 2019.2.7f2 Mono, x64)",
        "gameBuild_vi": "Bản GOG 1.14.37.14 (Unity 2019.2.7f2 Mono, x64)",
        "tested": "Tested in a scratch copy of the GOG build 1.14.37.14 (GOG Galaxy not running) with real F-key presses, the state read back from the game: god mode (HP 100/100 after two 30-damage hits through the game's damage method), gold 200 to 100,200, unlimited gold (a spend of 50 kept), roll ready after two uses and the hole fall skipped (control falls), speed 185 to 370, automap 1 to 11 of 11 minimap rooms on a real floor, heal 40 to 100, HP Potion IV kept 5/5, give item, teleport on a real floor (y -7.6 to 1551) and the menu in English and Vietnamese. The install on this PC was started once (about 30 seconds): the trainer and the Vietnamese plugin loaded and no original game file changed (0 of 316). The installer and uninstaller passed 20 of 20 sandbox tests, and both packs in both orders 11 of 11. NOT tested: flying through walls and bosses with god mode on, real enemy hits and traps, a real shop buy, walking into a real hole, a real potion use, F10 on the boss-door branch, long play, starting through GOG Galaxy, GOG Verify / Repair, and an install on another PC (only fake folders and this PC's registry key).",
        "tested_vi": "Đã thử trong một bản sao thử của bản GOG 1.14.37.14 (GOG Galaxy không chạy) bằng phím F thật, trạng thái được đọc lại từ game: bất tử (HP 100/100 sau hai lần nhận 30 sát thương qua hàm sát thương của game), vàng 200 lên 100.200, vàng vô hạn (trừ 50 vẫn giữ nguyên), lăn sẵn sàng sau hai lần dùng và bỏ qua rơi hố (đối chứng: vẫn rơi), tốc độ 185 lên 370, tự mở bản đồ 1 lên 11 trên 11 phòng bản đồ nhỏ ở một tầng thật, hồi máu 40 lên 100, HP Potion IV giữ 5/5, thêm vật phẩm, dịch chuyển ở một tầng thật (y -7,6 thành 1551) và menu tiếng Anh và tiếng Việt. Bản cài trên máy này đã được mở một lần (khoảng 30 giây): trainer và plugin Việt hóa đều nạp được và không file game gốc nào bị đổi (0 trên 316). Trình cài và gỡ đạt 20 trên 20 bài thử trong sandbox, và cả hai gói theo cả hai thứ tự đạt 11 trên 11. CHƯA thử: bay xuyên tường và boss khi bật bất tử, đòn đánh thật của quái và bẫy, một lần mua đồ thật, đi vào một cái hố thật, dùng thuốc thật, F10 ở nhánh cửa boss, chơi lâu, mở game qua GOG Galaxy, GOG Verify / Repair, và cài trên máy khác (chỉ thử trên thư mục giả và khóa registry của máy này).",
        "warnings": [
          "Only the GOG build 1.14.37.14 is supported. The installer checks Moonlighter.exe and Assembly-CSharp.dll by SHA-256 and refuses any other build, and a game update stops it until a new pack is made.",
          "What you get is saved. Gold of 5,000 / 50,000 / 100,000 / 1,000,000 unlocks the gold achievements in your save, so back up %USERPROFILE%\\AppData\\LocalLow\\11BitStudios\\Moonlighter first if you want a clean save.",
          "God mode (F1) flies: that is the game's own behaviour. If you get stuck in a wall or a boss fight does not start, turn it off, or set GodModeStyle = block in the config. Flying through walls and bosses was not tested.",
          "The game has no jump: F4 is a roll without cooldown plus no hole fall. Single-player only.",
          "Antivirus may flag winhttp.dll, the BepInEx loader. GOG Verify / Repair does not remove the files. Close GOG Galaxy while you test, because it may sync save files."
        ],
        "warnings_vi": [
          "Chỉ hỗ trợ bản GOG 1.14.37.14. Trình cài kiểm tra Moonlighter.exe và Assembly-CSharp.dll bằng SHA-256 và từ chối mọi bản khác, và một bản cập nhật game sẽ làm nó dừng cho tới khi có gói mới.",
          "Những gì bạn nhận được sẽ được lưu. Vàng đạt 5.000 / 50.000 / 100.000 / 1.000.000 sẽ mở các thành tựu vàng trong save, nên hãy sao lưu %USERPROFILE%\\AppData\\LocalLow\\11BitStudios\\Moonlighter trước nếu muốn giữ save sạch.",
          "Bất tử (F1) làm Will bay: đó là hành vi của chính game. Nếu bị kẹt trong tường hoặc trận boss không bắt đầu, hãy tắt nó, hoặc đặt GodModeStyle = block trong file cấu hình. Bay xuyên tường và boss chưa được thử.",
          "Game không có nút nhảy: F4 là lăn không hồi chiêu cộng không rơi hố. Chỉ dùng chơi đơn.",
          "Phần mềm diệt virus có thể báo winhttp.dll, bộ nạp BepInEx. Verify / Repair của GOG không xóa các file này. Hãy tắt GOG Galaxy khi thử, vì nó có thể đồng bộ file save."
        ],
        "install": [
          "Download the ZIP and extract it anywhere (keep all files together).",
          "Close the game (and GOG Galaxy if you can).",
          "Double-click Install.bat. It finds the game from the GOG registry, then by searching the drives. If it cannot, drag the game folder (the one with Moonlighter.exe) onto the window or onto Install.bat.",
          "Start the game (from GOG Galaxy or Moonlighter.exe). A small menu appears on the left of the screen.",
          "F9 hides or shows the menu. Back up your save first (see the warnings)."
        ],
        "install_vi": [
          "Tải tệp ZIP và giải nén ở bất kỳ đâu (giữ các tệp cùng nhau).",
          "Tắt game (và tắt GOG Galaxy nếu được).",
          "Bấm đúp Install.bat. Trình cài tự tìm game qua registry của GOG, rồi tìm trong các ổ đĩa. Nếu không thấy, kéo thư mục game (thư mục có Moonlighter.exe) thả vào cửa sổ hoặc lên Install.bat.",
          "Mở game (từ GOG Galaxy hoặc Moonlighter.exe). Menu nhỏ hiện ở bên trái màn hình.",
          "F9 để ẩn hoặc hiện menu. Hãy sao lưu save trước (xem phần cảnh báo)."
        ],
        "uninstall": "Close the game and double-click Uninstall.bat: it removes the trainer. The shared BepInEx loader is removed only when no other plugin is left and this pack added it. Saves are never touched.",
        "uninstall_vi": "Tắt game rồi bấm đúp Uninstall.bat: nó gỡ trainer. Bộ nạp BepInEx dùng chung chỉ bị gỡ khi không còn plugin nào khác và chính gói này đã thêm nó. Bản lưu không bao giờ bị đụng tới.",
        "pack": {
          "version": "v1.0.0",
          "url": "https://github.com/drak905/Drake-Trainer/raw/main/packages/Moonlighter-Vietnamese-v1.zip",
          "summary": "Adds Tiếng Việt as the 14th language of the game, the last entry in Options > Game > Language. About 3,370 game texts are translated (menus, options, tutorial, items, recipes, bestiary, quests, townspeople, notes, endings, and the Wanderer DLC and mobile texts); the two credits texts and any text without a translation stay English. The game's own pixel font Fairfax is used (it has every Vietnamese letter), so the look stays like the original, and the pack ships no font. No game file is edited: a BepInEx 5 plugin adds the language in memory and reads vi.tsv next to it. The installer only accepts GOG build 1.14.37.14, and Uninstall.bat sets the saved language back to English after a hash-checked backup of options.ini. Seen in the game (dev copy): the language list with Vietnamese, the main menu after a restart, tone marks, intro captions, the loading screen, the first dungeon room and HUD, Options (Game, Graphics, Sound, Controls), a town house and the inventory. NOT seen: shops and price tags, quests and the town board, the bestiary, Pete's notes, Zenon's stories, townspeople dialogue, merchant upgrades, recipes and enchanting, the ending and credits, the pause menu, game-over, and the DLC and mobile texts. 39 texts are longer than the game's length hint, and text drawn inside pictures (logo, signs) stays English. The translation is machine-assisted and has not been read by a native speaker. Works together with the trainer (they share one BepInEx loader), in any install order.",
          "summary_vi": "Thêm Tiếng Việt làm ngôn ngữ thứ 14 của game, là mục cuối trong Options > Game > Language. Khoảng 3.370 đoạn chữ của game được dịch (menu, tùy chọn, hướng dẫn, vật phẩm, công thức, bestiary, nhiệm vụ, người dân thị trấn, ghi chú, kết thúc, và chữ của DLC Wanderer và bản mobile); hai đoạn credits và mọi đoạn chưa có bản dịch vẫn là tiếng Anh. Font pixel Fairfax có sẵn của game được dùng (nó có đủ chữ cái tiếng Việt), nên giao diện vẫn giống bản gốc, và gói không kèm font nào. Không sửa file game nào: một plugin BepInEx 5 thêm ngôn ngữ vào bộ nhớ và đọc vi.tsv nằm cạnh nó. Trình cài chỉ nhận bản GOG 1.14.37.14, và Uninstall.bat đặt lại ngôn ngữ đã lưu về English sau khi sao lưu options.ini có kiểm tra hash. Đã thấy trong game (bản sao dev): danh sách ngôn ngữ có Tiếng Việt, menu chính sau khi khởi động lại, dấu thanh, chữ intro, màn hình tải, phòng hầm ngục đầu tiên và HUD, Options (Game, Graphics, Sound, Controls), một căn nhà trong thị trấn và túi đồ. CHƯA thấy: cửa hàng và bảng giá, nhiệm vụ và bảng thị trấn, bestiary, ghi chú của Pete, truyện của Zenon, hội thoại của người dân, nâng cấp thương nhân, công thức và phù phép, kết thúc và credits, menu tạm dừng, game-over, và chữ của DLC và bản mobile. 39 đoạn dài hơn gợi ý độ dài của game, và chữ vẽ trong hình (logo, biển hiệu) vẫn là tiếng Anh. Bản dịch có hỗ trợ máy, chưa có người Việt bản ngữ đọc lại. Dùng chung được với trainer (cùng một bộ nạp BepInEx), cài theo thứ tự nào cũng được."
        }
      },
      {
        "id": "berserk-boy",
        "title": "Berserk Boy",
        "version": "v1.0.0",
        "engine": "GameMaker Studio 2 (YYC, 64-bit)",
        "injection": "Native Proxy DLL (winmm.dll) + MinHook + ImGui D3D11",
        "thumbnail": "assets/thumbnails/berserkboy.jpg",
        "downloadUrl": "https://github.com/drak905/Drake-Trainer/raw/main/packages/BerserkBoy-Trainer-v1.zip",
        "repoFolder": "trainers/39.Berserk-Boy",
        "hasTranslation": true,
        "translationName": "Vietnamese v1.0.0",
        "tags": [
          "Action",
          "Platformer",
          "GameMaker",
          "Native C++",
          "ImGui Overlay",
          "In-Game Menu",
          "Has Translation"
        ],
        "description": "Portable in-game trainer for Berserk Boy (GOG build 1.0.6, BERSERK BOY.exe 0.0.6.3, GameMaker YYC, 64-bit, single-player): one winmm.dll proxy with an ImGui menu (F10 or Insert) and one F-key per feature. No game file is edited, and GOG Galaxy is not needed to start the game or to use the trainer. The installer checks BERSERK BOY.exe by SHA-256 and refuses any other build. The game has no map and no items, so F7 (lives, energy and berserk) takes the place of unlimited items and F8 (unlock all worlds in the save, experimental) takes the place of show all items on the map. Money is the shop's bank money; coins picked up inside a level are not changed. Cheats change your save. Seen working in a scratch copy of the game with real F-keys: the menu in English and Vietnamese, god mode (direct damage calls only), refill, add money, unlimited money, speed x2 and air jump (both in the hub area) and unlimited lives, energy and berserk. Works together with the Vietnamese pack (it does not touch data.win).",
        "description_vi": "Trainer chạy ngay trong game cho Berserk Boy (bản GOG 1.0.6, BERSERK BOY.exe 0.0.6.3, GameMaker YYC, 64-bit, chơi một người): một tệp winmm.dll proxy với menu ImGui (F10 hoặc Insert) và mỗi tính năng một phím F. Không sửa file game nào, và không cần GOG Galaxy để mở game hay dùng trainer. Trình cài kiểm tra BERSERK BOY.exe bằng SHA-256 và từ chối mọi bản khác. Game không có bản đồ và không có vật phẩm, nên F7 (mạng, năng lượng và berserk) thay cho vật phẩm vô hạn và F8 (mở khóa mọi thế giới trong save, thử nghiệm) thay cho hiện mọi vật phẩm trên bản đồ. Tiền là tiền ngân hàng của cửa hàng; xu nhặt trong màn chơi không đổi. Gian lận làm đổi bản lưu. Đã thấy chạy trong một bản sao thử của game bằng phím F thật: menu tiếng Anh và tiếng Việt, bất tử (chỉ qua lệnh sát thương gọi trực tiếp), hồi đầy, thêm tiền, tiền vô hạn, tốc độ x2 và nhảy trên không (cả hai ở khu trung tâm) và mạng, năng lượng, berserk vô hạn. Dùng chung được với gói Việt hóa (trainer không đụng tới data.win).",
        "features": [
          "In-game menu (F10 / Insert)",
          "God Mode (F1)",
          "Refill health, energy, berserk (F2)",
          "Add Money (F3, shop bank money)",
          "Unlimited Money (F4)",
          "2x Move Speed (F5)",
          "Unlimited Jump in the air (F6)",
          "Unlimited lives / energy / berserk (F7, the game has no items)",
          "Unlock all worlds (F8, experimental, the game has no map)"
        ],
        "features_vi": [
          "Menu trong game (F10 / Insert)",
          "Bất tử (F1)",
          "Hồi đầy máu, năng lượng, berserk (F2)",
          "Thêm tiền (F3, tiền ngân hàng của cửa hàng)",
          "Tiền vô hạn (F4)",
          "Tốc độ di chuyển x2 (F5)",
          "Nhảy vô hạn trên không (F6)",
          "Mạng / năng lượng / berserk vô hạn (F7, game không có vật phẩm)",
          "Mở khóa mọi thế giới (F8, thử nghiệm, game không có bản đồ)"
        ],
        "hotkeys": [
          {
            "key": "F10 / Insert",
            "effect": "Show / hide the trainer menu (the menu lists every feature with its state). Seen: F10 opens it, in English and Vietnamese, with 'hooks 3/3'. Insert was not pressed.",
            "effect_vi": "Hiện / ẩn menu trainer (menu liệt kê mọi tính năng cùng trạng thái). Đã thấy: F10 mở menu, bằng tiếng Anh và tiếng Việt, với 'hooks 3/3'. Phím Insert chưa được bấm."
          },
          {
            "key": "F1",
            "effect": "God mode (toggle). Seen: with God mode on, a direct call of the game's own damage function was blocked (health stayed 8 of 8); with it off the same call took health to 7. NOT tested: real enemies, spikes and pits. Instant-kill pits and crush traps may still kill.",
            "effect_vi": "Bất tử (bật / tắt). Đã thấy: khi bật, một lần gọi trực tiếp hàm sát thương của game bị chặn (máu giữ 8 trên 8); khi tắt, cùng lệnh làm máu xuống 7. CHƯA thử: quái thật, gai và hố. Hố chết ngay và bẫy nghiền vẫn có thể giết."
          },
          {
            "key": "F2",
            "effect": "Refill health, energy and berserk (press). Seen: health 3 of 8 went back to 8 and the HUD bar filled; berserk 10 went to 100.",
            "effect_vi": "Hồi đầy máu, năng lượng và berserk (bấm một lần). Đã thấy: máu 3 trên 8 về lại 8 và thanh máu trên HUD đầy; berserk 10 lên 100."
          },
          {
            "key": "F3",
            "effect": "Add money (press; the amount is set in the menu, default 10,000). It is the shop's bank money. Seen: with the step at 1,000 the upgrade shop showed 0001000.",
            "effect_vi": "Thêm tiền (bấm một lần; số tiền chỉnh trong menu, mặc định 10.000). Đó là tiền ngân hàng của cửa hàng. Đã thấy: với mức 1.000, cửa hàng nâng cấp hiện 0001000."
          },
          {
            "key": "F4",
            "effect": "Unlimited money (toggle): the bank money is kept at 9,999,999. Coins picked up inside a level are not changed. Seen: money set to 0 with F4 on went back to 9999999 within a second.",
            "effect_vi": "Tiền vô hạn (bật / tắt): tiền ngân hàng được giữ ở 9.999.999. Xu nhặt trong màn chơi không đổi. Đã thấy: tiền đặt về 0 khi bật F4 trở lại 9999999 trong vòng một giây."
          },
          {
            "key": "F5",
            "effect": "Move speed x2 (toggle), on the ground and in the air. Seen in the hub area: the same 600 ms key hold moved Kei 216 px with it off and 420 px with it on. NOT tested inside a real level.",
            "effect_vi": "Tốc độ di chuyển x2 (bật / tắt), trên mặt đất và trên không. Đã thấy ở khu trung tâm: cùng một lần giữ phím 600 ms, Kei đi 216 px khi tắt và 420 px khi bật. CHƯA thử trong màn chơi thật."
          },
          {
            "key": "F6",
            "effect": "Unlimited jump (toggle): press jump again in the air as often as you like (air jump). Seen in the hub area: 8 quick jump taps lifted Kei 275 px with it on; with it off the same taps gave only one small jump. NOT tested inside a real level.",
            "effect_vi": "Nhảy vô hạn (bật / tắt): bấm nhảy lại khi đang ở trên không bao nhiêu lần cũng được (nhảy trên không). Đã thấy ở khu trung tâm: 8 lần bấm nhảy nhanh nâng Kei 275 px khi bật; khi tắt chỉ được một cú nhảy nhỏ. CHƯA thử trong màn chơi thật."
          },
          {
            "key": "F7",
            "effect": "Unlimited lives, energy and berserk (toggle): lives 99, energy and berserk always full. The game has no items, so this takes the place of 'unlimited items'. Seen: lives 1 became 99, berserk 5 became 100, energy 70 became 150.",
            "effect_vi": "Mạng, năng lượng và berserk vô hạn (bật / tắt): 99 mạng, năng lượng và berserk luôn đầy. Game không có vật phẩm nên chức năng này thay cho 'vật phẩm vô hạn'. Đã thấy: mạng 1 lên 99, berserk 5 lên 100, năng lượng 70 lên 150."
          },
          {
            "key": "F8",
            "effect": "Unlock all worlds in the save (press, experimental). The game has no map, so this takes the place of 'show all items on the map'. NOT seen working: the action runs, but the pause menu showed no change, so the effect is unproven.",
            "effect_vi": "Mở khóa mọi thế giới trong save (bấm một lần, thử nghiệm). Game không có bản đồ nên chức năng này thay cho 'hiện mọi vật phẩm trên bản đồ'. CHƯA thấy hiệu quả: lệnh có chạy, nhưng menu tạm dừng không đổi gì, nên tác dụng chưa được chứng minh."
          }
        ],
        "store": "GOG",
        "steamUrl": "https://store.steampowered.com/app/1561340",
        "gameBuild": "GOG build 1.0.6 (BERSERK BOY.exe 0.0.6.3, GameMaker YYC, 64-bit)",
        "gameBuild_vi": "Bản GOG 1.0.6 (BERSERK BOY.exe 0.0.6.3, GameMaker YYC, 64-bit)",
        "tested": "Tested in a scratch copy of the GOG build (new save, the hub area and the start of Mission One), GOG Galaxy not needed, with real F10 / F-key presses and the state read back: menu in English and Vietnamese, god mode (a direct call of the game's damage function: health stayed 8 of 8 with it on, went to 7 with it off), refill (health 3 to 8, berserk 10 to 100), add money (shop showed 0001000), unlimited money (0 went back to 9999999), speed x2 (216 px to 420 px in the same 600 ms), air jump (275 px climb in 8 taps, one small jump with it off) and unlimited lives, energy and berserk (lives 1 to 99). The trainer was installed in the real game folder once and started: hooks 3/3, overlay up, Vietnamese menu, F1, F3 and F5 reacted; only winmm.dll and bb_install.json were added and no original game file changed. The installer and uninstaller passed the sandbox tests (install, install again, uninstall, foreign winmm.dll restored, changed exe refused). NOT tested: god mode against real enemies, spikes and pits (instant-kill pits and crush traps may still kill), F8 unlock all worlds (no visible effect seen), speed x2 and air jump inside a real level, Retro mode, a game controller, GOG Galaxy running at the same time, fullscreen exclusive and other resolutions, other builds than 0.0.6.3, and an install on another PC.",
        "tested_vi": "Đã thử trong một bản sao thử của bản GOG (save mới, khu trung tâm và đầu Mission One), không cần GOG Galaxy, bằng phím F10 / phím F thật và đọc lại trạng thái: menu tiếng Anh và tiếng Việt, bất tử (một lần gọi trực tiếp hàm sát thương của game: máu giữ 8 trên 8 khi bật, xuống 7 khi tắt), hồi đầy (máu 3 lên 8, berserk 10 lên 100), thêm tiền (cửa hàng hiện 0001000), tiền vô hạn (0 trở lại 9999999), tốc độ x2 (216 px lên 420 px trong cùng 600 ms), nhảy trên không (leo 275 px trong 8 lần bấm, tắt thì chỉ một cú nhảy nhỏ) và mạng, năng lượng, berserk vô hạn (mạng 1 lên 99). Trainer đã được cài một lần vào thư mục game thật và mở game: hooks 3/3, overlay hiện, menu tiếng Việt, F1, F3 và F5 phản ứng; chỉ winmm.dll và bb_install.json được thêm vào và không file game gốc nào bị đổi. Trình cài và gỡ đạt các bài thử trong sandbox (cài, cài lại, gỡ, winmm.dll lạ được trả lại, exe bị đổi thì bị từ chối). CHƯA thử: bất tử trước quái thật, gai và hố (hố chết ngay và bẫy nghiền vẫn có thể giết), F8 mở khóa mọi thế giới (chưa thấy thay đổi nào), tốc độ x2 và nhảy trên không trong màn chơi thật, chế độ Retro, tay cầm, mở cùng lúc với GOG Galaxy, toàn màn hình độc quyền và độ phân giải khác, các bản khác 0.0.6.3, và cài trên máy khác.",
        "warnings": [
          "Only the GOG build 1.0.6 (BERSERK BOY.exe 0.0.6.3) is supported. The installer checks the exe by SHA-256 and refuses any other build; after a game update it stops until a new pack is made.",
          "Cheats change your save. Bank money, lives and unlocked worlds stay in the save after you uninstall. Back up %LOCALAPPDATA%\\Berserk_Boy_Release first if you want a clean save.",
          "The game has no map and no items. F7 (lives, energy, berserk) replaces unlimited items. F8 (unlock all worlds) replaces the map feature and is experimental: no visible effect was seen.",
          "Money is the shop's bank money. Coins picked up inside a level do not change. God mode was tried only with direct damage calls, so instant-kill pits and crush traps may still kill.",
          "Single-player only. Antivirus programs may flag any winmm.dll proxy; the source and SHA256SUMS.txt are in the pack. GOG Galaxy Verify / Repair may restore game files but leaves winmm.dll alone."
        ],
        "warnings_vi": [
          "Chỉ hỗ trợ bản GOG 1.0.6 (BERSERK BOY.exe 0.0.6.3). Trình cài kiểm tra exe bằng SHA-256 và từ chối mọi bản khác; sau khi game cập nhật nó sẽ dừng cho tới khi có gói mới.",
          "Gian lận làm đổi bản lưu. Tiền ngân hàng, mạng và thế giới đã mở khóa vẫn nằm trong save sau khi gỡ. Hãy sao lưu %LOCALAPPDATA%\\Berserk_Boy_Release trước nếu muốn giữ save sạch.",
          "Game không có bản đồ và không có vật phẩm. F7 (mạng, năng lượng, berserk) thay cho vật phẩm vô hạn. F8 (mở khóa mọi thế giới) thay cho chức năng bản đồ và còn đang thử nghiệm: chưa thấy tác dụng nào.",
          "Tiền là tiền ngân hàng của cửa hàng. Xu nhặt trong màn chơi không đổi. Bất tử chỉ được thử bằng lệnh sát thương gọi trực tiếp, nên hố chết ngay và bẫy nghiền vẫn có thể giết.",
          "Chỉ dùng chơi đơn. Phần mềm diệt virus có thể báo mọi winmm.dll proxy; mã nguồn và SHA256SUMS.txt nằm trong gói. Verify / Repair của GOG Galaxy có thể khôi phục file game nhưng không đụng tới winmm.dll."
        ],
        "install": [
          "Download the ZIP and extract it anywhere (keep all files together).",
          "Close Berserk Boy.",
          "Double-click Install.bat. It finds the game folder and checks that BERSERK BOY.exe is exactly version 0.0.6.3; any other build is refused and nothing is written.",
          "Start the game as usual (GOG Galaxy is not needed), load a save and press F10 (or Insert) to open the menu. Back up your save first (see the warnings)."
        ],
        "install_vi": [
          "Tải tệp ZIP và giải nén ở bất kỳ đâu (giữ các tệp cùng nhau).",
          "Đóng Berserk Boy.",
          "Bấm đúp Install.bat. Nó tự tìm thư mục game và kiểm tra BERSERK BOY.exe đúng phiên bản 0.0.6.3; bản khác bị từ chối và không ghi gì cả.",
          "Mở game như bình thường (không cần GOG Galaxy), tải một save rồi nhấn F10 (hoặc Insert) để mở menu. Hãy sao lưu save trước (xem phần cảnh báo)."
        ],
        "uninstall": "Close the game and double-click Uninstall.bat: it removes the trainer's winmm.dll and its bb_* files, and puts back a winmm.dll that was there before, if any. It never touches data.win, loc_all.csv or the texture files. Changes made to your save stay in the save.",
        "uninstall_vi": "Đóng game rồi bấm đúp Uninstall.bat: nó xóa winmm.dll của trainer và các tệp bb_*, rồi trả lại winmm.dll cũ nếu trước đó có. Không đụng tới data.win, loc_all.csv hay các tệp texture. Thay đổi đã ghi vào save vẫn nằm trong save.",
        "pack": {
          "version": "v1.0.0",
          "url": "https://github.com/drak905/Drake-Trainer/raw/main/packages/BerserkBoy-Vietnamese-v1.zip",
          "summary": "Puts Tiếng Việt in the place of the game's Simplified Chinese language: the game has no free language slot and its language list is built into the exe, so while the pack is installed Simplified Chinese is not available. Uninstall.bat brings it back (hash-checked; tested in a sandbox). About 1,450 game texts are translated (menus, options, shop, tutorials, dialogue, credits). New Vietnamese fonts are baked into the game's font pictures (Noto Sans, Saira Semi Condensed and Chakra Petch, SIL OFL 1.1, licences in the pack). The exe is not changed. Four files change: data.win (a small xdelta patch of the font tables and texture entries; the file is about 1 GB), loc_all.csv and two font textures. The installer only accepts GOG build 1.0.6 and checks every file by SHA-256. How to turn it on: on the first-start language screen, press Left twice from English and then Enter. Later: Options > LANGUAGE, press Enter, press Left once from Italiano, then Enter. The choice is saved. The game works without GOG Galaxy. Seen in the game (scratch copy): the language screen, title menu, options, data menu, the intro cutscene and several stage intros, the skip dialog, the pause menu and tone marks. NOT seen: the level-select screen (its font object was moved inside data.win), the shop, tutorial pop-ups, bosses and boss dialogue, hub NPC lines, credits, the key-rebind menu. A narrow box (for example shop text) may still cut a word. GOG Verify / Repair or a game update restores the originals: run Install.bat again. The translation is machine-assisted and has not been read by a native speaker. Works together with the trainer, in any install order.",
          "summary_vi": "Đặt Tiếng Việt vào chỗ của ngôn ngữ Tiếng Trung giản thể: game không có chỗ trống cho ngôn ngữ mới và danh sách ngôn ngữ nằm trong file exe, nên khi cài gói này sẽ không còn Tiếng Trung giản thể. Uninstall.bat đem nó trở lại (có kiểm tra hash; đã thử trong sandbox). Khoảng 1.450 đoạn chữ của game được dịch (menu, tùy chọn, cửa hàng, hướng dẫn, hội thoại, credit). Font tiếng Việt mới được nhúng vào ảnh font của game (Noto Sans, Saira Semi Condensed và Chakra Petch, SIL OFL 1.1, giấy phép nằm trong gói). File exe không bị đổi. Bốn file thay đổi: data.win (một bản vá xdelta nhỏ cho bảng font và mục texture; file nặng khoảng 1 GB), loc_all.csv và hai texture font. Trình cài chỉ nhận bản GOG 1.0.6 và kiểm tra từng file bằng SHA-256. Cách bật: ở màn hình chọn ngôn ngữ lần đầu, từ English bấm Left hai lần rồi Enter. Sau đó: Options > LANGUAGE, bấm Enter, bấm Left một lần từ Italiano, rồi Enter. Lựa chọn được lưu lại. Game chạy được mà không cần GOG Galaxy. Đã thấy trong game (bản sao thử): màn hình ngôn ngữ, menu chính, tùy chọn, menu dữ liệu, cảnh phim mở đầu và vài đoạn mở màn, hộp thoại bỏ qua cảnh phim, menu tạm dừng và dấu thanh. CHƯA thấy: màn hình chọn màn chơi (font của nó được dời chỗ trong data.win), cửa hàng, bảng hướng dẫn, boss và hội thoại boss, lời NPC ở khu trung tâm, credits, menu gán phím. Khung hẹp (ví dụ chữ cửa hàng) vẫn có thể cắt một từ. Verify / Repair của GOG hoặc bản cập nhật game sẽ khôi phục file gốc: hãy chạy lại Install.bat. Bản dịch có hỗ trợ máy, chưa có người Việt bản ngữ đọc lại. Dùng chung được với trainer, cài theo thứ tự nào cũng được."
        }
      },
      {
        "id": "midnight-fight-express",
        "title": "Midnight Fight Express",
        "version": "v1.0.0",
        "engine": "Unity IL2CPP (D3D11, 2020.3.32f1, x64)",
        "injection": "Native Proxy DLL (version.dll) + MinHook + ImGui D3D11 + il2cpp C API by name",
        "thumbnail": "assets/thumbnails/midnightfightexpress.jpg",
        "downloadUrl": "https://github.com/drak905/Drake-Trainer/raw/main/packages/MidnightFightExpress-Trainer-v1.zip",
        "repoFolder": "trainers/40.Midnight-Fight-Express",
        "hasTranslation": true,
        "translationName": "Vietnamese v1.0.0",
        "tags": [
          "Action",
          "Beat 'em up",
          "Unity",
          "Native C++",
          "ImGui Overlay",
          "In-Game Menu",
          "Has Translation"
        ],
        "description": "Portable in-game trainer for Midnight Fight Express (GOG build 1.021, Unity 2020.3.32f1, IL2CPP, x64): a version.dll proxy with MinHook and a Dear ImGui menu drawn inside the game window (F9 or Insert), with one F-key per feature. No game file is edited. It finds the game's il2cpp classes and methods by name, not by offset, and hooks 8 methods. The game has no jump button, so there is no unlimited jump; F4 (no fall death and unlimited stamina) is the nearest feature. Cheats can affect GOG achievements and leaderboards, and money changed by the trainer stays in the save, so back up first. Tried with real keys in a real game start: the menu, god mode (flag only), add money, unlimited money, the fall-death flag, speed x2, full heal and rage, the menu language switch and diagnostics. Works together with the Vietnamese pack (winmm.dll): both loaded, 8 of 8 and 5 of 5 hooks.",
        "description_vi": "Trainer chạy ngay trong game cho Midnight Fight Express (bản GOG 1.021, Unity 2020.3.32f1, IL2CPP, x64): một tệp version.dll proxy với MinHook và menu Dear ImGui vẽ trong cửa sổ game (F9 hoặc Insert), mỗi tính năng một phím F. Không sửa file game nào. Trainer tìm class và method il2cpp của game theo tên chứ không theo offset, và hook 8 method. Game không có nút nhảy nên không có nhảy vô hạn; F4 (không chết khi rơi và thể lực vô hạn) là tính năng gần nhất. Gian lận có thể ảnh hưởng tới thành tích và bảng xếp hạng của GOG, và tiền do trainer đổi vẫn nằm trong save, nên hãy sao lưu trước. Đã thử bằng phím thật trong một lần mở game thật: menu, bất tử (chỉ cờ), thêm tiền, tiền vô hạn, cờ không chết khi rơi, tốc độ x2, hồi đầy máu và rage, đổi ngôn ngữ menu và chẩn đoán. Dùng chung được với gói Việt hóa (winmm.dll): cả hai cùng nạp, 8 trên 8 và 5 trên 5 hook.",
        "features": [
          "In-game menu (F9 / Insert)",
          "God Mode (F1)",
          "Add Money and skill points (F2)",
          "Unlimited Money (F3)",
          "No fall death and unlimited stamina (F4)",
          "2x Move Speed (F5)",
          "Show pickups, weapons, characters (F6, unproven)",
          "Full heal and rage (F7)",
          "Unlimited ammo and unbreakable weapons (F8, not tested)",
          "Trainer menu language VI / EN (F11)"
        ],
        "features_vi": [
          "Menu trong game (F9 / Insert)",
          "Bất tử (F1)",
          "Thêm tiền và điểm kỹ năng (F2)",
          "Tiền vô hạn (F3)",
          "Không chết khi rơi và thể lực vô hạn (F4)",
          "Tốc độ di chuyển x2 (F5)",
          "Hiện vật phẩm, vũ khí, nhân vật (F6, chưa được chứng minh)",
          "Hồi đầy máu và rage (F7)",
          "Đạn vô hạn và vũ khí không hỏng (F8, chưa thử)",
          "Ngôn ngữ menu trainer VI / EN (F11)"
        ],
        "hotkeys": [
          {
            "key": "F9 / Insert",
            "effect": "Show / hide the trainer menu (drawn inside the game window). Seen: the menu opens and ImGui draws over the game, in 4 game starts including the real folder.",
            "effect_vi": "Hiện / ẩn menu trainer (vẽ ngay trong cửa sổ game). Đã thấy: menu mở và ImGui vẽ đè lên game, trong 4 lần mở game, kể cả trong thư mục game thật."
          },
          {
            "key": "F1",
            "effect": "God mode (toggle). Seen: the game reported immortal on, health 100 of 100. NOT tested against a real hit: no enemy was reached, and the blocked-hit counter stayed 0.",
            "effect_vi": "Bất tử (bật / tắt). Đã thấy: game báo bất tử đang bật, máu 100 trên 100. CHƯA thử trước một đòn đánh thật: chưa gặp quái nào và bộ đếm đòn bị chặn vẫn bằng 0."
          },
          {
            "key": "F2",
            "effect": "+10,000 money and +10 skill points (press). Seen: money 1,500 became 11,500.",
            "effect_vi": "+10.000 tiền và +10 điểm kỹ năng (bấm một lần). Đã thấy: tiền 1.500 lên 11.500."
          },
          {
            "key": "F3",
            "effect": "Unlimited money (toggle). Seen: money pinned to 999,999.",
            "effect_vi": "Tiền vô hạn (bật / tắt). Đã thấy: tiền được giữ ở 999.999."
          },
          {
            "key": "F4",
            "effect": "No fall death and unlimited stamina (toggle). Seen: the game's no-fall-death flag set to 1 and stamina 100 of 100. NOT tested against a real fall: I did not fall off a ledge.",
            "effect_vi": "Không chết khi rơi và thể lực vô hạn (bật / tắt). Đã thấy: cờ không chết khi rơi của game bằng 1 và thể lực 100 trên 100. CHƯA thử với một cú rơi thật: chưa rơi khỏi gờ nào."
          },
          {
            "key": "F5",
            "effect": "Move speed x2 (toggle). Seen: walking speed measured from the player position. The default mode uses the animator speed: about 6.3 units/s against 3.5 to 4.6 normal (about x1.8), player only. Mode 3 (Time.timeScale, about 7.0, enemies too) can be chosen in MFETrainer\\mfe_trainer.ini.",
            "effect_vi": "Tốc độ di chuyển x2 (bật / tắt). Đã thấy: tốc độ đi bộ đo từ vị trí nhân vật. Chế độ mặc định dùng tốc độ animator: khoảng 6,3 đơn vị/giây so với 3,5 đến 4,6 bình thường (khoảng x1,8), chỉ người chơi. Chế độ 3 (Time.timeScale, khoảng 7,0, quái cũng nhanh theo) chọn được trong MFETrainer\\mfe_trainer.ini."
          },
          {
            "key": "F6",
            "effect": "Show pickups, weapons and characters (toggle). NOT working as far as seen: the four show flags are set, but no highlight was seen on screen in the tutorial or the gym. Treat it as unproven.",
            "effect_vi": "Hiện vật phẩm nhặt, vũ khí và nhân vật (bật / tắt). CHƯA thấy hiệu quả: bốn cờ hiển thị được bật, nhưng không thấy viền sáng nào trên màn hình trong phần hướng dẫn hay phòng tập. Coi như chưa được chứng minh."
          },
          {
            "key": "F7",
            "effect": "Full heal and rage (press). Seen: rage (energy) 0 became 100. Health and stamina were already full, so a heal from low health was not seen.",
            "effect_vi": "Hồi đầy máu và rage (bấm một lần). Đã thấy: rage (năng lượng) 0 lên 100. Máu và thể lực đã đầy sẵn, nên chưa thấy hồi máu từ mức thấp."
          },
          {
            "key": "F8",
            "effect": "Unlimited ammo and weapons that do not break (toggle). NOT tested: the toggle works, but no gun or enemy was reachable, and the ammo-kept and weapon-pinned counters stayed 0.",
            "effect_vi": "Đạn vô hạn và vũ khí không hỏng (bật / tắt). CHƯA thử: nút bật tắt hoạt động, nhưng không với tới khẩu súng hay quái nào, và bộ đếm đạn được giữ và vũ khí được ghim vẫn bằng 0."
          },
          {
            "key": "F11",
            "effect": "Trainer menu language, Vietnamese / English. Seen: the menu switches to Vietnamese and back.",
            "effect_vi": "Ngôn ngữ của menu trainer, tiếng Việt / tiếng Anh. Đã thấy: menu đổi sang tiếng Việt và đổi lại."
          },
          {
            "key": "F12",
            "effect": "Write diagnostics to MFETrainer\\mfe_trainer.log. Seen: the log gets a diag block.",
            "effect_vi": "Ghi chẩn đoán vào MFETrainer\\mfe_trainer.log. Đã thấy: log có thêm khối diag."
          }
        ],
        "store": "GOG",
        "steamUrl": "https://store.steampowered.com/app/1390410",
        "gameBuild": "GOG build 1.021 (GameAssembly.dll SHA-256 680D78DD...E9C2, Unity 2020.3.32f1, IL2CPP, x64)",
        "gameBuild_vi": "Bản GOG 1.021 (GameAssembly.dll SHA-256 680D78DD...E9C2, Unity 2020.3.32f1, IL2CPP, x64)",
        "tested": "Tried in the game (new game, tutorial level and the gym level; the real game folder with the Vietnamese pack installed; one real start, 8 of 8 hooks, ImGui overlay up). Keys sent in order: F9, F9, F2, F3, F1, F7, F4, F8, F12, F5, F11, F9. Read back from the log: money 1,500 to 11,500 (F2), money pinned to 999,999 (F3), immortal on with health 100 of 100 (F1), rage 0 to 100 (F7), the fall-death flag set to 1 (F4), a diag block (F12), and the menu in Vietnamese after F11. Speed x2 (F5) was measured from the player position (default animator mode about x1.8). The trainer and the Vietnamese pack were loaded together in that real start (8 of 8 and 5 of 5 hooks), and the installers passed fake-folder tests in both install orders. NOT tested: F6 (show items: flags set, no highlight seen, unproven), F8 (ammo and weapons: no gun or enemy reachable), one-hit kill (menu only, off by default), god mode against real enemy hits (no enemy reached), F4 against a real fall, playing with GOG Galaxy closed (the game always started with Galaxy running), other GOG builds, a game controller and game updates. A teleport-to-enemy test crashed the game and that code was removed.",
        "tested_vi": "Đã thử trong game (game mới, màn hướng dẫn và màn phòng tập; thư mục game thật có cài gói Việt hóa; một lần mở game thật, 8 trên 8 hook, lớp phủ ImGui hiện). Phím đã gửi theo thứ tự: F9, F9, F2, F3, F1, F7, F4, F8, F12, F5, F11, F9. Đọc lại từ log: tiền 1.500 lên 11.500 (F2), tiền được giữ ở 999.999 (F3), bất tử bật với máu 100 trên 100 (F1), rage 0 lên 100 (F7), cờ không chết khi rơi bằng 1 (F4), khối diag (F12), và menu tiếng Việt sau khi bấm F11. Tốc độ x2 (F5) được đo từ vị trí nhân vật (chế độ animator mặc định khoảng x1,8). Trainer và gói Việt hóa được nạp cùng nhau trong lần mở game thật đó (8 trên 8 và 5 trên 5 hook), và trình cài đạt bài thử trên thư mục giả theo cả hai thứ tự cài. CHƯA thử: F6 (hiện vật phẩm: cờ đã bật, không thấy viền sáng, chưa được chứng minh), F8 (đạn và vũ khí: không với tới súng hay quái), hạ gục một đòn (chỉ có trong menu, mặc định tắt), bất tử trước đòn đánh thật của quái (chưa gặp quái), F4 với một cú rơi thật, chơi khi đã đóng GOG Galaxy (game luôn được mở khi Galaxy đang chạy), các bản GOG khác, tay cầm và các bản cập nhật game. Một bài thử dịch chuyển tới quái đã làm game sập và đoạn mã đó đã bị gỡ.",
        "warnings": [
          "Only the GOG build 1.021 is supported (GameAssembly.dll SHA-256 680D78DD...E9C2). The installer checks the hash and warns when the game was updated. Other GOG builds, a game controller and game updates were not tested.",
          "Cheats can affect GOG Galaxy achievements and leaderboards. The trainer never calls the game's achievement reset, complete-level or unlock-all functions, but money, health and speed changes can still change what you earn, and it cannot take anything back.",
          "Money stays in the save. The game keeps saves through the GOG Galaxy SDK (MFE*.dat in the Galaxy Storage folder). Back up your save first if you want to go back.",
          "F6 (show items), F8 (ammo and weapons), one-hit kill, god mode against real hits and the F4 fall protection are NOT tested. The game has no jump button, so there is no unlimited jump.",
          "Single-player only. Antivirus programs may flag any version.dll proxy; the full source and SHA256SUMS.txt are in the pack. A foreign version.dll is kept as version.dll.orig and put back on uninstall."
        ],
        "warnings_vi": [
          "Chỉ hỗ trợ bản GOG 1.021 (GameAssembly.dll SHA-256 680D78DD...E9C2). Trình cài kiểm tra hash và cảnh báo khi game đã cập nhật. Các bản GOG khác, tay cầm và các bản cập nhật game chưa được thử.",
          "Gian lận có thể ảnh hưởng tới thành tích và bảng xếp hạng của GOG Galaxy. Trainer không bao giờ gọi các hàm đặt lại thành tích, hoàn thành màn hay mở khóa tất cả của game, nhưng thay đổi tiền, máu và tốc độ vẫn có thể đổi những gì bạn nhận được, và không thể lấy lại.",
          "Tiền vẫn nằm trong save. Game lưu qua GOG Galaxy SDK (MFE*.dat trong thư mục Storage của Galaxy). Hãy sao lưu save trước nếu muốn quay lại.",
          "F6 (hiện vật phẩm), F8 (đạn và vũ khí), hạ gục một đòn, bất tử trước đòn đánh thật và bảo vệ khi rơi của F4 CHƯA được thử. Game không có nút nhảy nên không có nhảy vô hạn.",
          "Chỉ dùng chơi đơn. Phần mềm diệt virus có thể báo mọi version.dll proxy; mã nguồn đầy đủ và SHA256SUMS.txt nằm trong gói. version.dll lạ được giữ thành version.dll.orig và trả lại khi gỡ."
        ],
        "install": [
          "Close the game, then download the ZIP and extract it anywhere (keep all files together).",
          "Double-click Install.bat. It finds the game through the GOG registry key, or drag the game folder onto Install.bat. It checks GameAssembly.dll and warns when the game was updated.",
          "Start the game, open or start a game and press F9 (or Insert) to open the trainer menu. Press F11 for the Vietnamese menu.",
          "Back up your save first (see the warnings)."
        ],
        "install_vi": [
          "Đóng game, rồi tải tệp ZIP và giải nén ở bất kỳ đâu (giữ các tệp cùng nhau).",
          "Bấm đúp Install.bat. Nó tìm thư mục game qua khóa registry của GOG, hoặc bạn kéo thả thư mục game lên Install.bat. Nó kiểm tra GameAssembly.dll và cảnh báo khi game đã cập nhật.",
          "Mở game, vào hoặc tạo một game rồi nhấn F9 (hoặc Insert) để mở menu trainer. Nhấn F11 để chuyển menu sang tiếng Việt.",
          "Hãy sao lưu save trước (xem phần cảnh báo)."
        ],
        "uninstall": "Close the game and double-click Uninstall.bat: it removes the trainer's version.dll and its log and settings files in MFETrainer, and puts back a version.dll that was there before, if any. Saves are never touched, so changes made to your save stay in the save. It does not touch the Vietnamese pack (winmm.dll, MFEVietnamese).",
        "uninstall_vi": "Đóng game rồi bấm đúp Uninstall.bat: nó xóa version.dll của trainer cùng các tệp log và cài đặt trong MFETrainer, rồi trả lại version.dll cũ nếu trước đó có. Save không bao giờ bị đụng tới, nên thay đổi đã ghi vào save vẫn nằm trong save. Nó không đụng tới gói Việt hóa (winmm.dll, MFEVietnamese).",
        "pack": {
          "version": "v1.0.0",
          "url": "https://github.com/drak905/Drake-Trainer/raw/main/packages/MidnightFightExpress-Vietnamese-v1.zip",
          "summary": "Adds Tiếng Việt as an extra language: the 10th entry, after Portuguese (Brazil). No game file is changed and no language is removed. The pack is one winmm.dll proxy (5 hooks on the game's LocalizationManager) and one text file, MFEVietnamese\\strings_vi.tsv, with 3,189 keys (3,103 translated; 77 texts that are empty in English stay empty). A missing key falls back to the English text. Character and brand names stay in English. Supported build: GOG 1.021 (GameAssembly.dll SHA-256 680D78DD...E9C2). On any other build the DLL stays inert and the installer stops. How to turn it on: start the game, open Settings > Language (it shows English) and press Left once to reach Tiếng Việt. The pack was installed in the real game folder and started once: all 5 hooks worked, the main menu and the language list were seen in Vietnamese with correct tone marks and no empty boxes. Seen in a scratch copy of the game: main menu, settings, the new-game popup, the difficulty screen, dialogue (bold and colour tags work, speaker names stay English), the hideout hint and the pause menu. NOT seen: the combat HUD, the skills screens, the level summary, credits, most of the 3,189 strings, long strings in the hideout and skills panels, and the game's start after the pack is removed while Vietnamese is saved. Switch the game back to English (Settings > Language) before you uninstall, because the game stores the language choice. Works together with the trainer, in any install order. The translation is machine-assisted and has not been read by a native speaker.",
          "summary_vi": "Thêm Tiếng Việt làm ngôn ngữ phụ: mục thứ 10, sau Portuguese (Brazil). Không sửa file game nào và không xóa ngôn ngữ nào. Gói gồm một winmm.dll proxy (5 hook vào LocalizationManager của game) và một tệp văn bản MFEVietnamese\\strings_vi.tsv với 3.189 khóa (3.103 khóa đã dịch; 77 chuỗi trống trong bản tiếng Anh vẫn để trống). Khóa nào thiếu thì dùng lại bản tiếng Anh. Tên nhân vật và thương hiệu giữ nguyên tiếng Anh. Bản hỗ trợ: GOG 1.021 (GameAssembly.dll SHA-256 680D78DD...E9C2). Với bản khác, DLL không làm gì và trình cài dừng lại. Cách bật: mở game, vào Settings > Language (đang là English) rồi bấm Left một lần để tới Tiếng Việt. Gói đã được cài vào thư mục game thật và mở game một lần: cả 5 hook chạy, menu chính và danh sách ngôn ngữ hiện bằng tiếng Việt, dấu thanh đúng và không có ô trống. Đã thấy trong một bản sao thử của game: menu chính, cài đặt, hộp thoại game mới, màn chọn độ khó, hội thoại (thẻ chữ đậm và màu hoạt động, tên người nói vẫn là tiếng Anh), gợi ý ở hideout và menu tạm dừng. CHƯA thấy: HUD khi chiến đấu, các màn kỹ năng, bảng tổng kết màn chơi, credits, phần lớn trong 3.189 chuỗi, chuỗi dài trong bảng hideout và kỹ năng, và việc mở game sau khi gỡ gói trong lúc đang lưu tiếng Việt. Hãy chuyển game về English (Settings > Language) trước khi gỡ, vì game lưu lựa chọn ngôn ngữ. Dùng chung được với trainer, cài theo thứ tự nào cũng được. Bản dịch có hỗ trợ máy, chưa có người Việt bản ngữ đọc lại."
        }
      },
      {
        "id": "meganoid",
        "title": "Meganoid",
        "version": "v1.0.0",
        "engine": "Java 17 / libGDX (packr launcher, GOG v2.2.3)",
        "injection": "Second jar + wrapper main class (app\\Meganoid.json) with listener swap by reflection",
        "thumbnail": "assets/thumbnails/meganoid.jpg",
        "downloadUrl": "https://github.com/drak905/Drake-Trainer/raw/main/packages/Meganoid-Trainer-v1.zip",
        "repoFolder": "trainers/41.Meganoid",
        "hasTranslation": true,
        "translationName": "Vietnamese v1.0.0",
        "tags": [
          "Action",
          "Platformer",
          "Java / libGDX",
          "In-Game Menu",
          "Has Translation"
        ],
        "description": "Portable in-game trainer for Meganoid 2017 (GOG build v2.2.3; Java 17 bundled runtime, libGDX, packr launcher). The bundled runtime has no java.instrument module, so no -javaagent is possible: the trainer is a second jar (MeganoidTrainer.jar) plus a wrapper main class (drake.meganoid.Boot) set in app\\Meganoid.json. Meganoid.exe, Meganoid.jar and runtime\\ are not changed. Press F9 for the menu, with one key per feature (F1 to F8, F12). F11 is left to the Vietnamese pack. The game has no map, so F7 (show hidden items, lights on) is the nearest match to show all items on the map. Cheated values (lives, diamonds, items) are written into the run save when the game saves. If Steam is running and logged in while you play, cheating could unlock Steam achievements. A GOG Galaxy repair or update restores app\\Meganoid.json, so run Install.bat again. Tried with real key presses in a real game start: the menu, god mode (forced hit only), +100 diamonds, unlimited diamonds, unlimited items, full heal and the log; unlimited jump and speed x2 on a scratch copy. Works with the Vietnamese pack in either install order (17 of 17 installer checks on a fake folder; one real start with both loaded).",
        "description_vi": "Trainer chạy ngay trong game cho Meganoid 2017 (bản GOG v2.2.3; runtime Java 17 đi kèm, libGDX, launcher packr). Runtime đi kèm không có module java.instrument nên không dùng được -javaagent: trainer là một file jar thứ hai (MeganoidTrainer.jar) cùng một class main bọc ngoài (drake.meganoid.Boot) đặt trong app\\Meganoid.json. Meganoid.exe, Meganoid.jar và runtime\\ không bị sửa. Nhấn F9 để mở menu, mỗi tính năng một phím (F1 đến F8, F12). F11 dành cho gói Việt hóa. Game không có bản đồ nên F7 (hiện vật phẩm ẩn, bật đèn) là chức năng gần nhất với hiện mọi vật phẩm trên bản đồ. Giá trị đã gian lận (mạng, kim cương, vật phẩm) được ghi vào save của lượt chơi khi game lưu. Nếu Steam đang chạy và đăng nhập khi bạn chơi, gian lận có thể mở thành tựu Steam. GOG Galaxy sửa chữa hoặc cập nhật game sẽ trả app\\Meganoid.json về bản gốc, hãy chạy lại Install.bat. Đã thử bằng phím thật trong lần mở game thật: menu, bất tử (chỉ đòn đánh ép buộc), +100 kim cương, kim cương vô hạn, vật phẩm vô hạn, hồi đầy máu và log; nhảy vô hạn và tốc độ x2 trên bản sao thử. Dùng chung được với gói Việt hóa theo cả hai thứ tự cài (17 trên 17 kiểm tra của trình cài trên thư mục giả; một lần mở game thật có nạp cả hai).",
        "features": [
          "In-game menu (F9)",
          "God Mode (F1)",
          "Add 100 diamonds (F2)",
          "Unlimited diamonds (F3)",
          "Unlimited jump (F4)",
          "Unlimited items (F5)",
          "2x Move Speed (F6, player only)",
          "Show hidden items and lights on (F7, no map in this game)",
          "Full heal (F8)",
          "Diagnostics log (F12)"
        ],
        "features_vi": [
          "Menu trong game (F9)",
          "Bất tử (F1)",
          "Thêm 100 kim cương (F2)",
          "Kim cương vô hạn (F3)",
          "Nhảy vô hạn (F4)",
          "Vật phẩm vô hạn (F5)",
          "Tốc độ di chuyển x2 (F6, chỉ người chơi)",
          "Hiện vật phẩm ẩn và bật đèn (F7, game không có bản đồ)",
          "Hồi đầy máu (F8)",
          "Log chẩn đoán (F12)"
        ],
        "hotkeys": [
          {
            "key": "F9",
            "effect": "Show / hide the trainer menu. Seen: the menu draws over the game (scratch copy and the real folder). The menu auto-hides after 12 s unless F9 was pressed. The menu text is English only.",
            "effect_vi": "Hiện / ẩn menu trainer. Đã thấy: menu vẽ đè lên game (bản sao thử và thư mục game thật). Menu tự ẩn sau 12 giây nếu không bấm F9. Menu chỉ có tiếng Anh."
          },
          {
            "key": "F1",
            "effect": "God mode (toggle). Seen: lives kept full, and a forced hit (hitMe) was blocked (lives 3 to 3; without god mode the same call took 3 to 2 and the hero died). NOT tested against a real enemy, spike, pit or crush: only the forced hit was tried.",
            "effect_vi": "Bất tử (bật / tắt). Đã thấy: mạng luôn đầy, và một đòn đánh ép buộc (hitMe) bị chặn (mạng 3 giữ 3; khi tắt bất tử cùng lệnh đó làm mạng từ 3 xuống 2 và nhân vật chết). CHƯA thử với kẻ địch, gai, hố hay vật nghiền thật: chỉ thử đòn đánh ép buộc."
          },
          {
            "key": "F2",
            "effect": "+100 diamonds (press, up to 999). Seen: 0 became 100 (scratch copy and the real folder).",
            "effect_vi": "+100 kim cương (bấm một lần, tối đa 999). Đã thấy: 0 lên 100 (bản sao thử và thư mục game thật)."
          },
          {
            "key": "F3",
            "effect": "Unlimited diamonds (toggle). Seen: the HUD showed 999 and went back to 999 after the value was forced to 5. Only the in-run diamonds, never the career total.",
            "effect_vi": "Kim cương vô hạn (bật / tắt). Đã thấy: HUD hiện 999 và quay lại 999 sau khi giá trị bị ép về 5. Chỉ kim cương trong lượt chơi, không đụng tổng kim cương sự nghiệp."
          },
          {
            "key": "F4",
            "effect": "Unlimited jump (toggle). Seen on the scratch copy only: the log counted 2 extra air jumps after the first, and the height rose from 123 to 90 in the air; without F4 the third press landed. NOT shown in the real folder: there the jump key did not move the player (cause not found), so only the flags were set.",
            "effect_vi": "Nhảy vô hạn (bật / tắt). Chỉ thấy trên bản sao thử: log đếm được 2 lần nhảy thêm trên không sau lần đầu, và độ cao đi từ 123 xuống 90 trên không; khi tắt F4 lần bấm thứ ba thì rơi xuống. CHƯA cho thấy trong thư mục game thật: ở đó phím nhảy không làm nhân vật di chuyển (chưa tìm ra nguyên nhân), nên chỉ đặt được các cờ."
          },
          {
            "key": "F5",
            "effect": "Unlimited items (toggle). Seen: the inventory filled to the caps (items 1:9, 8:24, 9:9, 10:80, 12:16, 24:9). NOT tested: firing the weapons it fills.",
            "effect_vi": "Vật phẩm vô hạn (bật / tắt). Đã thấy: kho đồ đầy đến mức tối đa (vật phẩm 1:9, 8:24, 9:9, 10:80, 12:16, 24:9). CHƯA thử: bắn các vũ khí mà nó làm đầy."
          },
          {
            "key": "F6",
            "effect": "Speed x2 (toggle, player only by default). Seen on the scratch copy only: measured 1.5 px per frame without it, 3.0 px per frame with it. A second mode (speed_mode=2 in MeganoidTrainer\\meganoid_trainer.ini) renders the whole game twice per frame: also about x2, but enemies speed up too. NOT shown in the real folder: the player did not walk away from the start there, so only the flag was set.",
            "effect_vi": "Tốc độ x2 (bật / tắt, mặc định chỉ người chơi). Chỉ thấy trên bản sao thử: đo được 1,5 px mỗi khung hình khi tắt và 3,0 px mỗi khung hình khi bật. Chế độ thứ hai (speed_mode=2 trong MeganoidTrainer\\meganoid_trainer.ini) vẽ cả game hai lần mỗi khung hình: cũng khoảng x2 nhưng kẻ địch cũng nhanh theo. CHƯA cho thấy trong thư mục game thật: ở đó nhân vật không đi khỏi điểm xuất phát, nên chỉ đặt được cờ."
          },
          {
            "key": "F7",
            "effect": "Show hidden items and lights on (toggle). Flags only: the classic visor item was set and the dark-level flag forced off. NOT tested: no hidden item and no dark level was seen. The game has no map, so this is the nearest match to show all items on the map.",
            "effect_vi": "Hiện vật phẩm ẩn và bật đèn (bật / tắt). Chỉ đặt cờ: đã đặt vật phẩm kính classic và tắt cờ màn tối. CHƯA thử: chưa thấy vật phẩm ẩn hay màn tối nào. Game không có bản đồ nên đây là chức năng gần nhất với hiện mọi vật phẩm trên bản đồ."
          },
          {
            "key": "F8",
            "effect": "Full heal (press). Seen on the scratch copy: 1 life became 3. In the real folder it ran at full health (3 to 3).",
            "effect_vi": "Hồi đầy máu (bấm một lần). Đã thấy trên bản sao thử: 1 mạng lên 3. Trong thư mục game thật nó chạy khi đã đầy máu (3 giữ 3)."
          },
          {
            "key": "F12",
            "effect": "Write a diag block to MeganoidTrainer\\meganoid_trainer.log. Seen: the log gets the block (scratch copy and the real folder).",
            "effect_vi": "Ghi khối chẩn đoán vào MeganoidTrainer\\meganoid_trainer.log. Đã thấy: log có thêm khối đó (bản sao thử và thư mục game thật)."
          }
        ],
        "store": "GOG",
        "steamUrl": "https://store.steampowered.com/app/606030",
        "gameBuild": "GOG build v2.2.3 (Meganoid.jar SHA-256 84D888AB...C75738, Java 17 bundled runtime, libGDX 1.13.1)",
        "gameBuild_vi": "Bản GOG v2.2.3 (Meganoid.jar SHA-256 84D888AB...C75738, runtime Java 17 đi kèm, libGDX 1.13.1)",
        "tested": "Tried in the game with real keyboard events, reading the log, the HUD or a screenshot: on a scratch copy of the GOG build (GOG Galaxy running) and in one real start in the game folder. Seen: F9 menu over the game; F1 forced hit blocked (3 to 3 lives; without god mode 3 to 2 and the hero died); F2 diamonds 0 to 100; F3 HUD 999, back to 999 after a forced 5; F5 inventory filled to the caps; F8 1 to 3 lives (scratch; 3 to 3 in the real folder); F12 diag block. Scratch copy only: F4 (2 extra air jumps counted, height 123 to 90) and F6 (1.5 to 3.0 px per frame, player only; mode 2 about x2 per displayed frame, enemies too). In the real folder the jump key did not move the player and the player did not walk away from the start (cause not found), so F4 and F6 were not shown there, only their flags were set. NOT tested: F1 against real enemies, spikes, pits or crush (forced hit only); firing the weapons F5 fills; F7 on a real hidden item or dark level (flags only; the game has no map); F4 and F6 in the real folder; playing with GOG Galaxy closed; a game controller; Steam running; other game versions; long sessions; saving and loading a cheated run; a change of window size (overlay tried at 1920x1080 only).",
        "tested_vi": "Đã thử trong game bằng sự kiện bàn phím thật, đọc log, HUD hoặc ảnh chụp màn hình: trên một bản sao thử của bản GOG (GOG Galaxy đang chạy) và trong một lần mở game thật ở thư mục game. Đã thấy: menu F9 hiện đè lên game; F1 chặn được đòn đánh ép buộc (3 giữ 3 mạng; khi tắt bất tử là 3 xuống 2 và nhân vật chết); F2 kim cương 0 lên 100; F3 HUD hiện 999, quay lại 999 sau khi bị ép về 5; F5 kho đồ đầy đến mức tối đa; F8 1 lên 3 mạng (bản sao thử; 3 giữ 3 trong thư mục game thật); F12 khối chẩn đoán. Chỉ trên bản sao thử: F4 (đếm được 2 lần nhảy thêm trên không, độ cao 123 xuống 90) và F6 (1,5 lên 3,0 px mỗi khung hình, chỉ người chơi; chế độ 2 khoảng x2 mỗi khung hình hiển thị, kẻ địch cũng nhanh). Trong thư mục game thật phím nhảy không làm nhân vật nhảy và nhân vật không đi khỏi điểm xuất phát (chưa tìm ra nguyên nhân), nên F4 và F6 không được cho thấy ở đó, chỉ đặt được cờ của chúng. CHƯA thử: F1 với kẻ địch, gai, hố hay vật nghiền thật (chỉ đòn đánh ép buộc); bắn các vũ khí mà F5 làm đầy; F7 với vật phẩm ẩn hay màn tối thật (chỉ cờ; game không có bản đồ); F4 và F6 trong thư mục game thật; chơi khi đã đóng GOG Galaxy; tay cầm; Steam đang chạy; các phiên bản game khác; chơi lâu; lưu và nạp lại save đã gian lận; đổi kích cỡ cửa sổ (lớp phủ chỉ thử ở 1920x1080).",
        "warnings": [
          "Only the GOG build v2.2.3 is supported (Meganoid.jar SHA-256 84D888AB...C75738). The installer refuses any other Meganoid.jar and refuses to run while the game is running. Other game versions, Steam and Epic builds were not tested.",
          "Cheated lives, diamonds and items are written into your run save when the game saves. Back up C:\\Users\\<you>\\.prefs\\meganoid2017 and meganoid2017svg first if you care about your progress.",
          "If Steam is running and logged in while you play, cheating could unlock Steam achievements. The trainer never calls the game's item-giving, achievement or Steam functions.",
          "A GOG Galaxy repair or update restores app\\Meganoid.json and the trainer stops loading. Run Install.bat again.",
          "F1 against real hits, the F5 weapons, F7 on a hidden item or dark level, and F4 and F6 in the real folder are NOT tested. Do not start the game with the epic_cheat argument: the game uses F2 itself in that mode. Single-player only, use at your own risk."
        ],
        "warnings_vi": [
          "Chỉ hỗ trợ bản GOG v2.2.3 (Meganoid.jar SHA-256 84D888AB...C75738). Trình cài từ chối mọi Meganoid.jar khác và từ chối chạy khi game đang chạy. Các phiên bản game khác, bản Steam và Epic chưa được thử.",
          "Mạng, kim cương và vật phẩm đã gian lận được ghi vào save của lượt chơi khi game lưu. Hãy sao lưu C:\\Users\\<tên bạn>\\.prefs\\meganoid2017 và meganoid2017svg trước nếu bạn quan tâm tiến độ.",
          "Nếu Steam đang chạy và đăng nhập khi bạn chơi, gian lận có thể mở thành tựu Steam. Trainer không bao giờ gọi các hàm tặng vật phẩm, thành tựu hay Steam của game.",
          "GOG Galaxy sửa chữa hoặc cập nhật game sẽ trả app\\Meganoid.json về bản gốc và trainer ngừng nạp. Hãy chạy lại Install.bat.",
          "F1 trước đòn đánh thật, vũ khí của F5, F7 với vật phẩm ẩn hay màn tối, và F4, F6 trong thư mục game thật CHƯA được thử. Đừng mở game với tham số epic_cheat: ở chế độ đó game tự dùng F2. Chỉ dùng chơi đơn, tự chịu rủi ro."
        ],
        "install": [
          "Close the game, then download the ZIP and extract it anywhere (keep all files together).",
          "Run Install.bat. It finds the game through the GOG registry key, or drag the game folder (the one with Meganoid.exe) onto Install.bat. It checks Meganoid.jar and refuses any build other than GOG v2.2.3.",
          "Start the game as usual (GOG Galaxy shortcut or Meganoid.exe), start a level and press F9 for the trainer menu. The keys work only inside a level.",
          "Back up your save first (see the warnings)."
        ],
        "install_vi": [
          "Đóng game, rồi tải tệp ZIP và giải nén ở bất kỳ đâu (giữ các tệp cùng nhau).",
          "Chạy Install.bat. Nó tìm thư mục game qua khóa registry của GOG, hoặc bạn kéo thả thư mục game (thư mục có Meganoid.exe) lên Install.bat. Nó kiểm tra Meganoid.jar và từ chối mọi bản khác GOG v2.2.3.",
          "Mở game như bình thường (shortcut GOG Galaxy hoặc Meganoid.exe), vào một màn chơi rồi nhấn F9 để mở menu trainer. Các phím chỉ có tác dụng trong màn chơi.",
          "Hãy sao lưu save trước (xem phần cảnh báo)."
        ],
        "uninstall": "Close the game and run Uninstall.bat. It removes only the trainer (MeganoidTrainer.jar, the MeganoidTrainer folder and its entry in app\\Meganoid.json) and leaves the Vietnamese pack as it is. Saves are never touched, so cheated values already written to your save stay in the save.",
        "uninstall_vi": "Đóng game rồi chạy Uninstall.bat. Nó chỉ gỡ trainer (MeganoidTrainer.jar, thư mục MeganoidTrainer và mục của nó trong app\\Meganoid.json) và giữ nguyên gói Việt hóa. Save không bao giờ bị đụng tới, nên các giá trị đã gian lận ghi vào save vẫn nằm trong save.",
        "pack": {
          "version": "v1.0.0",
          "url": "https://github.com/drak905/Drake-Trainer/raw/main/packages/Meganoid-Vietnamese-v1.zip",
          "summary": "Vietnamese text for Meganoid 2017 (GOG v2.2.3). There is no language menu: once the pack is installed, the game shows Vietnamese, and F11 switches between Vietnamese and English at any time (the choice is kept for the next start). The pack is one file, MeganoidVI.jar, put at the front of classPath in app\\Meganoid.json; Meganoid.exe, Meganoid.jar and runtime\\ are not changed and mainClass is left alone. The game's pixel font has no accented letters, so the pack adds 67 Vietnamese capitals (A, E, I, O, U, Y with all marks, and Đ) made by script from the game's own glyphs. The game draws capitals only. Translation table: 372 strings and 14 wildcard rules, about 2,640 English words; a missing string shows in English. Seen in the game: the title prompt, options, stats, settings, keyboard setup, the first lines of the credits, the intro dialogue, the in-game hint, the item pickup page, the database list and an item page, the game-over screen, and F11 to English and back. In the real folder with the trainer installed, the Vietnamese title and the trainer F9 menu were both seen in one game. NOT seen: shop and replicator prompts, the hack station, world intermission texts, gamepad setup, high scores, load game, and the entity and world database pages (translated and checked by script only). Text inside pictures (logo, the HACK sign, level art) and the trainer menu stay English. Lines with marks are 1 to 2 pixels taller, so a few long texts may wrap to one more line. Works together with the trainer in either install order (sandbox test, 0 failures). GOG build v2.2.3 only (Meganoid.jar SHA-256 84D888AB...C75738). A GOG Galaxy repair or update restores app\\Meganoid.json: run Install.bat again. Uninstall.bat was tested in the sandbox, not on the real folder. Machine-assisted translation, not read by a native speaker.",
          "summary_vi": "Chữ tiếng Việt cho Meganoid 2017 (GOG v2.2.3). Game không có menu ngôn ngữ: cài gói xong là game hiện tiếng Việt, và F11 chuyển qua lại giữa tiếng Việt và tiếng Anh bất cứ lúc nào (lựa chọn được nhớ cho lần mở sau). Gói chỉ có một tệp, MeganoidVI.jar, đặt ở đầu classPath trong app\\Meganoid.json; Meganoid.exe, Meganoid.jar và runtime\\ không bị sửa và mainClass giữ nguyên. Phông pixel của game không có chữ có dấu, nên gói thêm 67 chữ hoa tiếng Việt (A, E, I, O, U, Y đủ dấu và Đ) được tạo bằng script từ chính các ký tự của game. Game chỉ vẽ chữ hoa. Bảng dịch: 372 chuỗi và 14 quy tắc ký tự đại diện, khoảng 2.640 từ tiếng Anh; chuỗi nào thiếu thì hiện tiếng Anh. Đã thấy trong game: dòng nhắc ở màn hình chính, tùy chọn, thống kê, cài đặt, cài phím, vài dòng đầu của credits, hội thoại mở đầu, gợi ý trong game, trang nhặt vật phẩm, danh sách cơ sở dữ liệu và một trang vật phẩm, màn hình kết thúc, và F11 sang tiếng Anh rồi về lại. Trong thư mục game thật có cài trainer, màn hình chính tiếng Việt và menu F9 của trainer đều hiện trong cùng một game. CHƯA thấy: lời nhắc ở cửa hàng và máy nhân bản, trạm hack, văn bản chuyển thế giới, cài tay cầm, bảng điểm cao, nạp game, và các trang cơ sở dữ liệu thực thể và thế giới (đã dịch và chỉ kiểm tra bằng script). Chữ nằm trong hình (logo, biển HACK, hình màn chơi) và menu trainer vẫn là tiếng Anh. Dòng có dấu cao hơn 1 đến 2 pixel nên vài đoạn dài có thể xuống thêm một dòng. Dùng chung được với trainer theo thứ tự cài nào cũng được (thử trong sandbox, 0 lỗi). Chỉ bản GOG v2.2.3 (Meganoid.jar SHA-256 84D888AB...C75738). GOG Galaxy sửa chữa hoặc cập nhật game sẽ trả app\\Meganoid.json về bản gốc: hãy chạy lại Install.bat. Uninstall.bat đã thử trong sandbox, chưa thử trên thư mục game thật. Bản dịch có hỗ trợ máy, chưa có người Việt bản ngữ đọc lại."
        }
      },
      {
        "id": "space-grunts",
        "title": "Space Grunts",
        "version": "v1.0.0",
        "engine": "Java 8 / libGDX 1.12.1 (packr launcher, GOG v1.7.5)",
        "injection": "Second jar + wrapper main class (config.json) with listener swap by reflection",
        "thumbnail": "assets/thumbnails/space-grunts.jpg",
        "downloadUrl": "https://github.com/drak905/Drake-Trainer/raw/main/packages/SpaceGrunts-Trainer-v1.zip",
        "repoFolder": "trainers/42.Space-Grunts",
        "hasTranslation": true,
        "translationName": "Vietnamese v1.0.0",
        "tags": [
          "Roguelike",
          "Turn-Based",
          "Java / libGDX",
          "In-Game Menu",
          "Has Translation"
        ],
        "description": "Portable in-game trainer for Space Grunts by Orangepixel (GOG build v1.7.5, game id 1538951699; Java 8u262, libGDX 1.12.1, packr launcher). The trainer is a second jar (SpaceGruntsTrainer.jar) plus a wrapper main class (drake.spacegrunts.Boot) set in config.json. spacegrunts.exe, spacegrunts.dat and jre\\ are not changed. Press F9 for the menu, with one key per feature (F1 to F6, F8, F12). F11 is left to the Vietnamese pack. Space Grunts is turn-based and has no money, no jumping and no walking speed, so three features use the closest thing the game has: F2 gives +1 level-up point and +2 key cards, F4 keeps an unlimited teleporter (and a home beacon) in your bag, and F5 makes the monsters skip every second round so you act twice per monster move. Cheated values (life, ammo, key cards, items) are written into your saved run when the game saves. A GOG Galaxy repair or update restores config.json, so run Install.bat again. Tried with real key presses in a real game start: the menu, F1 (forced hit only), F2, F3, F4, F5 (turn counter only, no monsters in view), F6, F8 and F12, on a scratch copy and in the real folder. Works with the Vietnamese pack in either install order (27 of 27 installer checks on a fake folder; one real start with both loaded).",
        "description_vi": "Trainer chạy ngay trong game cho Space Grunts của Orangepixel (bản GOG v1.7.5, game id 1538951699; Java 8u262, libGDX 1.12.1, launcher packr). Trainer là một file jar thứ hai (SpaceGruntsTrainer.jar) cùng một class main bọc ngoài (drake.spacegrunts.Boot) đặt trong config.json. spacegrunts.exe, spacegrunts.dat và jre\\ không bị sửa. Nhấn F9 để mở menu, mỗi tính năng một phím (F1 đến F6, F8, F12). F11 dành cho gói Việt hóa. Space Grunts là game theo lượt, không có tiền, không có nhảy và không có tốc độ đi bộ, nên ba tính năng dùng thứ gần nhất mà game có: F2 cho +1 điểm lên cấp và +2 thẻ khóa, F4 luôn giữ trong túi một teleporter vô hạn (và một home beacon), và F5 làm quái bỏ qua mỗi vòng thứ hai để bạn hành động hai lần cho mỗi lần quái di chuyển. Giá trị đã gian lận (máu, đạn, thẻ khóa, vật phẩm) được ghi vào save của lượt chơi khi game lưu. GOG Galaxy sửa chữa hoặc cập nhật game sẽ trả config.json về bản gốc, hãy chạy lại Install.bat. Đã thử bằng phím thật trong lần mở game thật: menu, F1 (chỉ đòn ép buộc), F2, F3, F4, F5 (chỉ bộ đếm lượt, không có quái trong tầm nhìn), F6, F8 và F12, trên bản sao thử và trong thư mục game thật. Dùng chung được với gói Việt hóa theo cả hai thứ tự cài (27 trên 27 kiểm tra của trình cài trên thư mục giả; một lần mở game thật có nạp cả hai).",
        "features": [
          "In-game menu (F9)",
          "God Mode (F1)",
          "Add money (F2): +1 level-up point and +2 key cards, the game has no money",
          "Unlimited ammo, key cards and items (F3)",
          "Unlimited jump (F4): unlimited teleporter and home beacon, the game has no jump",
          "Speed x2 (F5): monsters skip every second round, the game has no walking speed",
          "Show the whole map (F6)",
          "Full heal (F8)",
          "Status log (F12)"
        ],
        "features_vi": [
          "Menu trong game (F9)",
          "Bất tử (F1)",
          "Thêm tiền (F2): +1 điểm lên cấp và +2 thẻ khóa, game không có tiền",
          "Đạn, thẻ khóa và vật phẩm vô hạn (F3)",
          "Nhảy vô hạn (F4): teleporter và home beacon vô hạn, game không có nhảy",
          "Tốc độ x2 (F5): quái bỏ qua mỗi vòng thứ hai, game không có tốc độ đi bộ",
          "Hiện toàn bộ bản đồ (F6)",
          "Hồi đầy máu (F8)",
          "Log trạng thái (F12)"
        ],
        "hotkeys": [
          {
            "key": "F9",
            "effect": "Show / hide the trainer menu. Seen: the menu draws over the game, with ON / off marks and a status line at the bottom left (scratch copy and the real folder). Auto-hides after 12 s unless F9 was pressed. The menu text is English only.",
            "effect_vi": "Hiện / ẩn menu trainer. Đã thấy: menu vẽ đè lên game, có dấu ON / off và một dòng trạng thái ở góc dưới bên trái (bản sao thử và thư mục game thật). Tự ẩn sau 12 giây nếu không bấm F9. Menu chỉ có tiếng Anh."
          },
          {
            "key": "F1",
            "effect": "God mode (toggle). Seen: life stays full, a forced hit of 3 did nothing (18 to 18), and with F1 off a forced hit of 1 took 1 life (18 to 17). NOT tested against a real monster, acid, radiation, explosion or web.",
            "effect_vi": "Bất tử (bật / tắt). Đã thấy: máu luôn đầy, một đòn ép buộc 3 máu không có tác dụng (18 giữ 18), và khi tắt F1 một đòn ép buộc 1 máu trừ 1 máu (18 xuống 17). CHƯA thử với quái, axit, bức xạ, vụ nổ hay mạng nhện thật."
          },
          {
            "key": "F2",
            "effect": "\"Add money\" (press): the game is turn-based and has no money, so one press gives +1 level-up point and +2 key cards. Seen: points 0 to 1 and key cards 0 to 2. NOT tested: spending the point.",
            "effect_vi": "\"Thêm tiền\" (bấm một lần): game theo lượt và không có tiền, nên mỗi lần bấm cho +1 điểm lên cấp và +2 thẻ khóa. Đã thấy: điểm 0 lên 1 và thẻ khóa 0 lên 2. CHƯA thử: tiêu điểm đó."
          },
          {
            "key": "F3",
            "effect": "Unlimited ammo, key cards and items (toggle). Seen: ammo 0/0/0 to 99/99/99, key cards 0 to 9, and eight items (small and big absorber, shot doubler, triple shot, battle suit, super regen, gas mask, invisibility) set to 100 (permanent); switching off cleared the items. NOT tested: shooting with the ammo, opening a door with the key cards, being hit with the absorbers on.",
            "effect_vi": "Đạn, thẻ khóa và vật phẩm vô hạn (bật / tắt). Đã thấy: đạn 0/0/0 lên 99/99/99, thẻ khóa 0 lên 9, và tám vật phẩm (small và big absorber, shot doubler, triple shot, battle suit, super regen, gas mask, invisibility) đặt ở 100 (vĩnh viễn); tắt đi thì vật phẩm được xóa. CHƯA thử: bắn bằng đạn đó, mở cửa bằng thẻ khóa, bị đánh khi bật absorber."
          },
          {
            "key": "F4",
            "effect": "\"Unlimited jump\" (toggle): the game has no jump, so it keeps a teleporter and a home beacon in your bag (unlimited teleporter). Seen: both were put in the bag; after walking 2 tiles, using the teleporter moved the hero back (93,34 to 93,32) and a new teleporter was in the bag at once. NOT tested: a beacon placed on another tile, and the in-game inventory key.",
            "effect_vi": "\"Nhảy vô hạn\" (bật / tắt): game không có nhảy, nên phím này luôn giữ trong túi một teleporter và một home beacon (teleporter vô hạn). Đã thấy: cả hai được đưa vào túi; sau khi đi 2 ô, dùng teleporter đưa nhân vật về lại (93,34 về 93,32) và một teleporter mới có ngay trong túi. CHƯA thử: beacon đặt ở ô khác, và phím kho đồ trong game."
          },
          {
            "key": "F5",
            "effect": "\"Speed x2\" (toggle): the game has no walking speed, so the monsters skip every second round and you act twice per monster move. Seen: 6 turns with F5 on skipped the monster round 3 times. NOT tested with monsters in view, so the effect on real monsters was not seen.",
            "effect_vi": "\"Tốc độ x2\" (bật / tắt): game không có tốc độ đi bộ, nên quái bỏ qua mỗi vòng thứ hai và bạn hành động hai lần cho mỗi lần quái di chuyển. Đã thấy: 6 lượt khi bật F5 bỏ qua vòng quái 3 lần. CHƯA thử khi có quái trong tầm nhìn, nên chưa thấy tác dụng thật lên quái."
          },
          {
            "key": "F6",
            "effect": "Show the whole map (toggle). Seen: the map screen (key M) showed more of the level layout after F6 (one outlined room before, several after). NOT seen: item markers on the map; secret rooms were not checked.",
            "effect_vi": "Hiện toàn bộ bản đồ (bật / tắt). Đã thấy: màn hình bản đồ (phím M) hiện thêm bố cục màn sau khi nhấn F6 (trước đó một phòng có viền, sau đó nhiều phòng). CHƯA thấy: dấu vật phẩm trên bản đồ; phòng bí mật chưa được kiểm tra."
          },
          {
            "key": "F8",
            "effect": "Full heal (press). Seen: 17 to 18 on the scratch copy; in the real folder it ran at full health (18 to 18).",
            "effect_vi": "Hồi đầy máu (bấm một lần). Đã thấy: 17 lên 18 trên bản sao thử; trong thư mục game thật nó chạy khi đã đầy máu (18 giữ 18)."
          },
          {
            "key": "F12",
            "effect": "Write a status block to SpaceGruntsTrainer\\spacegrunts_trainer.log. Seen: the log gets the block (scratch copy and the real folder).",
            "effect_vi": "Ghi khối trạng thái vào SpaceGruntsTrainer\\spacegrunts_trainer.log. Đã thấy: log có thêm khối đó (bản sao thử và thư mục game thật)."
          }
        ],
        "store": "GOG",
        "gameBuild": "GOG build v1.7.5 (spacegrunts.dat SHA-256 BF9FFDD2...074016, Java 8u262, libGDX 1.12.1)",
        "gameBuild_vi": "Bản GOG v1.7.5 (spacegrunts.dat SHA-256 BF9FFDD2...074016, Java 8u262, libGDX 1.12.1)",
        "tested": "Tried in the game with real keyboard events, reading the log, the HUD or a screenshot: on a scratch copy of the GOG build (GOG Galaxy running, window 1080x720, character Captain, level 1) and in one real start in the game folder. Seen: F9 menu over the game; F1 forced hit of 3 blocked (18 to 18; with F1 off a hit of 1 took 18 to 17); F2 points 0 to 1 and key cards 0 to 2; F3 ammo 0 to 99, key cards 0 to 9 and eight items at 100, cleared when switched off; F4 teleporter and beacon in the bag, teleporter moved the hero back 2 tiles and was refilled; F5 6 turns skipped the monster round 3 times; F6 map screen showed more of the level; F8 17 to 18; F12 log block. NOT tested: F1 against a real monster, acid, radiation, explosion or web; spending the F2 point; shooting with the F3 ammo, opening a door with the key cards, being hit with the absorbers on; F4 with a beacon on another tile; F5 with monsters in view (turn counter only); F6 item markers on the map and secret rooms; fullscreen (the overlay was seen at 1080x720 only); other characters and later levels; GOG Galaxy closed; a game controller; Steam build; other game versions; long sessions; saving and loading a cheated run.",
        "tested_vi": "Đã thử trong game bằng sự kiện bàn phím thật, đọc log, HUD hoặc ảnh chụp màn hình: trên một bản sao thử của bản GOG (GOG Galaxy đang chạy, cửa sổ 1080x720, nhân vật Captain, màn 1) và trong một lần mở game thật ở thư mục game. Đã thấy: menu F9 hiện đè lên game; F1 chặn đòn ép buộc 3 máu (18 giữ 18; khi tắt F1 một đòn 1 máu làm 18 xuống 17); F2 điểm 0 lên 1 và thẻ khóa 0 lên 2; F3 đạn 0 lên 99, thẻ khóa 0 lên 9 và tám vật phẩm ở 100, được xóa khi tắt; F4 teleporter và beacon vào túi, teleporter đưa nhân vật về lại 2 ô và được bổ sung ngay; F5 6 lượt bỏ qua vòng quái 3 lần; F6 màn hình bản đồ hiện thêm bố cục màn; F8 17 lên 18; F12 khối log. CHƯA thử: F1 với quái, axit, bức xạ, vụ nổ hay mạng nhện thật; tiêu điểm của F2; bắn bằng đạn của F3, mở cửa bằng thẻ khóa, bị đánh khi bật absorber; F4 với beacon đặt ở ô khác; F5 khi có quái trong tầm nhìn (chỉ bộ đếm lượt); dấu vật phẩm trên bản đồ của F6 và phòng bí mật; toàn màn hình (lớp phủ chỉ thấy ở 1080x720); nhân vật khác và các màn sau; tắt GOG Galaxy; tay cầm; bản Steam; phiên bản game khác; chơi lâu; lưu và nạp lại save đã gian lận.",
        "warnings": [
          "Only the GOG build v1.7.5 is supported (spacegrunts.dat SHA-256 BF9FFDD2...074016). The installer refuses any other spacegrunts.dat, an unknown config.json layout, and refuses to run while the game is running. Steam builds and other versions were not tested.",
          "Cheated life, ammo, key cards and items are written into your saved run when the game saves (the game deletes the saved run when your character dies). Back up %APPDATA%\\spacegrunts and %APPDATA%\\spacegruntssavedgame first if you care about your progress.",
          "The GOG build uploads nothing. A Steam build of the same game might unlock achievements or send scores; this pack is made for the GOG build only.",
          "A GOG Galaxy repair or update restores config.json and both packs stop loading. Run Install.bat again.",
          "God mode against real monsters and hazards, F5 against real monsters, F6 item markers and fullscreen are NOT tested. Single-player only, use at your own risk."
        ],
        "warnings_vi": [
          "Chỉ hỗ trợ bản GOG v1.7.5 (spacegrunts.dat SHA-256 BF9FFDD2...074016). Trình cài từ chối mọi spacegrunts.dat khác, cấu trúc config.json lạ, và từ chối chạy khi game đang chạy. Bản Steam và các phiên bản khác chưa được thử.",
          "Máu, đạn, thẻ khóa và vật phẩm đã gian lận được ghi vào save của lượt chơi khi game lưu (game xóa save lượt chơi khi nhân vật chết). Hãy sao lưu %APPDATA%\\spacegrunts và %APPDATA%\\spacegruntssavedgame trước nếu bạn quan tâm tiến độ.",
          "Bản GOG không gửi gì lên mạng. Bản Steam của game này có thể mở thành tựu hoặc gửi điểm; gói này chỉ làm cho bản GOG.",
          "GOG Galaxy sửa chữa hoặc cập nhật game sẽ trả config.json về bản gốc và cả hai gói ngừng nạp. Hãy chạy lại Install.bat.",
          "Bất tử trước quái và bẫy thật, F5 trước quái thật, dấu vật phẩm của F6 và toàn màn hình CHƯA được thử. Chỉ dùng chơi đơn, tự chịu rủi ro."
        ],
        "install": [
          "Close the game, then download the ZIP and extract it anywhere (keep all files together).",
          "Run Install.bat. It finds the game through the GOG registry key, or drag the game folder (the one with spacegrunts.exe) onto Install.bat. It checks spacegrunts.dat and refuses any build other than GOG v1.7.5.",
          "Start the game as usual (GOG Galaxy shortcut or spacegrunts.exe), start a level and press F9 for the trainer menu. The keys work only while you play a level (not in menus, the pause menu or a pop-up).",
          "Back up your save first (see the warnings)."
        ],
        "install_vi": [
          "Đóng game, rồi tải tệp ZIP và giải nén ở bất kỳ đâu (giữ các tệp cùng nhau).",
          "Chạy Install.bat. Nó tìm thư mục game qua khóa registry của GOG, hoặc bạn kéo thả thư mục game (thư mục có spacegrunts.exe) lên Install.bat. Nó kiểm tra spacegrunts.dat và từ chối mọi bản khác GOG v1.7.5.",
          "Mở game như bình thường (shortcut GOG Galaxy hoặc spacegrunts.exe), vào một màn chơi rồi nhấn F9 để mở menu trainer. Các phím chỉ có tác dụng khi bạn đang chơi trong màn (không phải menu, menu tạm dừng hay hộp thông báo).",
          "Hãy sao lưu save trước (xem phần cảnh báo)."
        ],
        "uninstall": "Close the game and run Uninstall.bat. It removes only the trainer (SpaceGruntsTrainer.jar, the SpaceGruntsTrainer folder and its entry in config.json) and leaves the Vietnamese pack as it is. Saves are never touched, so cheated values already written to your save stay in the save.",
        "uninstall_vi": "Đóng game rồi chạy Uninstall.bat. Nó chỉ gỡ trainer (SpaceGruntsTrainer.jar, thư mục SpaceGruntsTrainer và mục của nó trong config.json) và giữ nguyên gói Việt hóa. Save không bao giờ bị đụng tới, nên các giá trị đã gian lận ghi vào save vẫn nằm trong save.",
        "pack": {
          "version": "v1.0.0",
          "url": "https://github.com/drak905/Drake-Trainer/raw/main/packages/SpaceGrunts-Vietnamese-v1.zip",
          "summary": "Vietnamese text for Space Grunts v1.7.5 (GOG build, game id 1538951699). There is no language menu: once the pack is installed, the game shows Vietnamese, and F11 switches between Vietnamese and English at any time (the choice is kept for the next start). The pack is one file, SpaceGruntsVI.jar, put at the front of classPath in config.json; spacegrunts.exe, spacegrunts.dat and jre\\ are not changed and mainClass is left alone. The game's pixel font has no accented letters, so the pack adds 67 Vietnamese capitals (A, E, I, O, U, Y with all marks, and Đ) made by script from the game's own glyphs. The game draws capitals only. Translation table: about 530 strings and 28 rules for texts the game builds (counters, \"killed by ...\", level names), about 2,340 English words; a missing string shows in English. Seen in the game: the title prompt, main menu, new game / daily menu, options, keyboard setup, character select (names, descriptions, skill labels), the intro dialogue, the first tutorial box, the empty inventory, the level map screen, the pause menu, the stats and data menu, the stored datacards list, the empty moonbase log, and F11 to English and back (in menus and in a level). In the real folder with the trainer installed, the Vietnamese menu, the trainer F9 menu and F11 were all seen in one game. NOT seen: monster datacard pages, moonbase log entries, the weapon and skill upgrade pages, survivor trade, the CPU screen, item pickup pop-ups, the death screen, leaderboards, the statistics page, daily-run screens, touch and gamepad hints (translated and checked by script only). Text inside pictures (the logo, HUD labels such as \"2 HIT\", level art) and the trainer menu stay English. Lines with marks are 1 pixel taller. Works together with the trainer in either install order (sandbox test, 0 failures, also with the real trainer installer). GOG build v1.7.5 only (spacegrunts.dat SHA-256 BF9FFDD2...074016). A GOG Galaxy repair or update restores config.json: run Install.bat again. Uninstall.bat was tested in the sandbox, not on the real folder. Machine-assisted translation, not read by a native speaker.",
          "summary_vi": "Chữ tiếng Việt cho Space Grunts v1.7.5 (bản GOG, game id 1538951699). Game không có menu ngôn ngữ: cài gói xong là game hiện tiếng Việt, và F11 chuyển qua lại giữa tiếng Việt và tiếng Anh bất cứ lúc nào (lựa chọn được nhớ cho lần mở sau). Gói chỉ có một tệp, SpaceGruntsVI.jar, đặt ở đầu classPath trong config.json; spacegrunts.exe, spacegrunts.dat và jre\\ không bị sửa và mainClass giữ nguyên. Phông pixel của game không có chữ có dấu, nên gói thêm 67 chữ hoa tiếng Việt (A, E, I, O, U, Y đủ dấu và Đ) được tạo bằng script từ chính các ký tự của game. Game chỉ vẽ chữ hoa. Bảng dịch: khoảng 530 chuỗi và 28 quy tắc cho chữ game tự ghép (số đếm, \"bị ... giết\", tên màn), khoảng 2.340 từ tiếng Anh; chuỗi nào thiếu thì hiện tiếng Anh. Đã thấy trong game: dòng nhắc ở màn hình chính, menu chính, menu game mới / hằng ngày, tùy chọn, cài phím, chọn nhân vật (tên, mô tả, nhãn kỹ năng), hội thoại mở đầu, khung hướng dẫn đầu tiên, kho đồ trống, màn bản đồ, menu tạm dừng, menu thống kê và dữ liệu, danh sách thẻ dữ liệu đã lưu, nhật ký căn cứ trống, và F11 sang tiếng Anh rồi về lại (trong menu và trong màn chơi). Trong thư mục game thật có cài trainer, menu tiếng Việt, menu F9 của trainer và F11 đều hiện trong cùng một game. CHƯA thấy: trang thẻ dữ liệu quái vật, mục nhật ký căn cứ, trang nâng cấp vũ khí và kỹ năng, trao đổi với người sống sót, màn CPU, thông báo nhặt vật phẩm, màn chết, bảng xếp hạng, trang thống kê, màn chơi hằng ngày, gợi ý cảm ứng và tay cầm (đã dịch và chỉ kiểm tra bằng script). Chữ nằm trong hình (logo, nhãn như \"2 HIT\", hình màn chơi) và menu trainer vẫn là tiếng Anh. Dòng có dấu cao hơn 1 pixel. Dùng chung được với trainer theo thứ tự cài nào cũng được (thử trong sandbox, 0 lỗi, cả với trình cài trainer thật). Chỉ bản GOG v1.7.5 (spacegrunts.dat SHA-256 BF9FFDD2...074016). GOG Galaxy sửa chữa hoặc cập nhật game sẽ trả config.json về bản gốc: hãy chạy lại Install.bat. Uninstall.bat đã thử trong sandbox, chưa thử trên thư mục game thật. Bản dịch có hỗ trợ máy, chưa có người Việt bản ngữ đọc lại."
        }
      },
      {
        "id": "space-grunts-2",
        "title": "Space Grunts 2",
        "version": "v1.0.0",
        "engine": "Java 8 / libGDX 1.11.0 (packr launcher, GOG v2.0.1b)",
        "injection": "Second jar + wrapper main class (config.json) with listener swap by reflection",
        "thumbnail": "assets/thumbnails/space-grunts-2.jpg",
        "downloadUrl": "https://github.com/drak905/Drake-Trainer/raw/main/packages/SpaceGrunts2-Trainer-v1.zip",
        "repoFolder": "trainers/43.Space-Grunts-2",
        "hasTranslation": true,
        "translationName": "Vietnamese v1.0.0",
        "tags": [
          "Roguelike",
          "Turn-Based",
          "Java / libGDX",
          "In-Game Menu",
          "Has Translation"
        ],
        "description": "Portable in-game trainer for Space Grunts 2 by Orangepixel (GOG build v2.0.1b, game id 1682258648; Java 8u262, libGDX 1.11.0, packr launcher). The trainer is a second jar (SpaceGrunts2Trainer.jar) plus a wrapper main class (drake.spacegrunts2.Boot) set in config.json. spacegrunts2.exe, spacegrunts2.dat and jre\\ are not changed. Press F9 for the menu, with one key per feature (F1 to F6, F8, F12). F11 is left to the Vietnamese pack. Space Grunts 2 is a turn-based card game and has no money, no jumping and no walking speed, so three features use the closest thing the game has: F2 gives one level-up per press, F4 puts Teleport and Beam Out cards in your deck that never run out, and F5 gives an extra map step per monster round and an extra card per fight round. Cheated values (skill points, level, cards at 999) are written into your saved run when the game saves. F1 pauses near a level exit so the saved health is real. With F3 and F5 on, a turn is closed after 6 cards so the game's 8 card slots do not overflow. A GOG Galaxy repair or update restores config.json, so run Install.bat again. The game shows its own newsletter pop-up when you quit; the trainer leaves it alone. Tried with real key presses on a scratch copy: the menu, F1 to F6, F8 and F12. In the real folder only the install, the hook and the menu toggles were tried (the start stayed on the main menu). Works with the Vietnamese pack in either install order (27 of 27 installer checks on a fake folder).",
        "description_vi": "Trainer chạy ngay trong game cho Space Grunts 2 của Orangepixel (bản GOG v2.0.1b, game id 1682258648; Java 8u262, libGDX 1.11.0, launcher packr). Trainer là một file jar thứ hai (SpaceGrunts2Trainer.jar) cùng một class main bọc ngoài (drake.spacegrunts2.Boot) đặt trong config.json. spacegrunts2.exe, spacegrunts2.dat và jre\\ không bị sửa. Nhấn F9 để mở menu, mỗi tính năng một phím (F1 đến F6, F8, F12). F11 dành cho gói Việt hóa. Space Grunts 2 là game thẻ bài theo lượt, không có tiền, không có nhảy và không có tốc độ đi bộ, nên ba tính năng dùng thứ gần nhất mà game có: F2 cho một cấp mỗi lần bấm, F4 đặt vào bộ bài thẻ Teleport và Beam Out không bao giờ hết, và F5 cho thêm một bước đi mỗi vòng quái và thêm một thẻ mỗi vòng đánh bài. Giá trị đã gian lận (điểm kỹ năng, cấp độ, thẻ ở mức 999) được ghi vào save của lượt chơi khi game lưu. F1 tạm dừng gần lối ra nên máu được lưu là máu thật. Khi bật cả F3 và F5, một lượt bị đóng sau 6 thẻ để 8 ô thẻ của game không bị tràn. GOG Galaxy sửa chữa hoặc cập nhật game sẽ trả config.json về bản gốc, hãy chạy lại Install.bat. Game tự hiện hộp đăng ký bản tin khi thoát; trainer không đụng tới. Đã thử bằng phím thật trên một bản sao thử: menu, F1 đến F6, F8 và F12. Trong thư mục game thật chỉ thử cài đặt, hook và bật / tắt menu (lần mở đó dừng ở menu chính). Dùng chung được với gói Việt hóa theo cả hai thứ tự cài (27 trên 27 kiểm tra của trình cài trên thư mục giả).",
        "features": [
          "In-game menu (F9)",
          "God Mode (F1)",
          "Add money (F2): one level-up per press, the game has no money",
          "Unlimited cards, items and keys (F3)",
          "Unlimited jump (F4): Teleport and Beam Out cards that never run out, the game has no jump",
          "Speed x2 (F5): an extra map step per monster round and an extra card per fight round, the game has no walking speed",
          "Show the whole level (F6)",
          "Full heal (F8)",
          "Status log (F12)"
        ],
        "features_vi": [
          "Menu trong game (F9)",
          "Bất tử (F1)",
          "Thêm tiền (F2): một cấp mỗi lần bấm, game không có tiền",
          "Thẻ, vật phẩm và chìa khóa vô hạn (F3)",
          "Nhảy vô hạn (F4): thẻ Teleport và Beam Out không bao giờ hết, game không có nhảy",
          "Tốc độ x2 (F5): thêm một bước đi mỗi vòng quái và thêm một thẻ mỗi vòng đánh bài, game không có tốc độ đi bộ",
          "Hiện toàn bộ màn chơi (F6)",
          "Hồi đầy máu (F8)",
          "Log trạng thái (F12)"
        ],
        "hotkeys": [
          {
            "key": "F9",
            "effect": "Show / hide the trainer menu. Seen: the menu draws over the game (scratch copy and the real folder). It hides by itself after 12 s unless F9 was pressed. The menu text is English only. Mouse clicks on the menu were not tried.",
            "effect_vi": "Hiện / ẩn menu trainer. Đã thấy: menu vẽ đè lên game (bản sao thử và thư mục game thật). Tự ẩn sau 12 giây nếu không bấm F9. Menu chỉ có tiếng Anh. Chưa thử bấm chuột vào menu."
          },
          {
            "key": "F1",
            "effect": "God mode (toggle): health is set to 999, so hits do nothing; switching off puts the real health back (24/24). It pauses within 3 tiles of a level exit, so the level-end save holds real values. Seen: a forced hit of 50 was wiped at once (999 to 949 to 999), one real monster hit in a card fight (1 damage) was absorbed, and the level-end save then showed energy 24. NOT tested: a long fight against strong monsters, floor hazards (acid, fire) and traps.",
            "effect_vi": "Bất tử (bật / tắt): máu được đặt 999 nên mọi đòn đánh vô hiệu; tắt đi thì máu thật quay lại (24/24). Phím tự tạm dừng khi bạn ở trong 3 ô quanh lối ra của màn, nên lần lưu cuối màn giữ giá trị thật. Đã thấy: một đòn ép buộc 50 sát thương bị xóa ngay (999 xuống 949 rồi về 999), một đòn thật của quái trong trận đánh bài (1 sát thương) bị hấp thụ, và lần lưu cuối màn cho energy 24. CHƯA thử: trận dài với quái mạnh, bẫy sàn (axit, lửa) và các loại bẫy."
          },
          {
            "key": "F2",
            "effect": "\"Add money\" (press): the game is turn-based and has no money, so one press is one level-up (+1 skill point; attack, defense and tech each +1). Works on the map only. Seen: level 1 to 2, skill points 0 to 1, attack / defense / tech 3/2/1 to 4/3/2. NOT tested: spending the skill point.",
            "effect_vi": "\"Thêm tiền\" (bấm một lần): game theo lượt và không có tiền, nên mỗi lần bấm là lên một cấp (+1 điểm kỹ năng; tấn công, phòng thủ và công nghệ mỗi thứ +1). Chỉ dùng được trên bản đồ. Đã thấy: cấp 1 lên 2, điểm kỹ năng 0 lên 1, tấn công / phòng thủ / công nghệ 3/2/1 lên 4/3/2. CHƯA thử: tiêu điểm kỹ năng."
          },
          {
            "key": "F3",
            "effect": "Unlimited cards, items and keys (toggle): every card in the deck and bag is set to 999 uses and the red and blue keys stay on; switching off restores the normal use counts. Seen: all 32 deck cards showed 999, both keys on, and a card played in a fight stayed in hand.",
            "effect_vi": "Thẻ, vật phẩm và chìa khóa vô hạn (bật / tắt): mọi thẻ trong bộ bài và túi được đặt 999 lần dùng, chìa đỏ và chìa xanh luôn có; tắt đi thì số lần dùng về bình thường. Đã thấy: cả 32 thẻ trong bộ bài hiện 999, cả hai chìa bật, và thẻ đã đánh trong trận vẫn ở trong tay."
          },
          {
            "key": "F4",
            "effect": "\"Unlimited jump\" (toggle): the game has no jump, so this puts a Teleport card and a Beam Out card at the top of the deck and keeps them from being used up (cards that never run out). Seen: both cards were in the next fight's hand; playing Beam Out ended the fight and the card stayed in hand; playing Teleport once ended the fight and the card stayed in hand. NOT checked: where the hero landed after the Teleport card.",
            "effect_vi": "\"Nhảy vô hạn\" (bật / tắt): game không có nhảy, nên phím này đặt một thẻ Teleport và một thẻ Beam Out lên đầu bộ bài và không cho chúng hết (thẻ không bao giờ hết). Đã thấy: cả hai thẻ có trong tay ở trận sau; đánh Beam Out kết thúc trận và thẻ vẫn ở trong tay; đánh Teleport một lần kết thúc trận và thẻ vẫn ở trong tay. CHƯA kiểm tra: nhân vật đáp xuống đâu sau thẻ Teleport."
          },
          {
            "key": "F5",
            "effect": "\"Speed x2\" (toggle): the game has no walking speed. On the map the monsters move only every second step, so you get an extra map step per monster round; in a card fight you may play 2 cards in the first turn of each round. A turn is closed after 6 cards (with F3 on, cards never leave the hand). Seen: on the map the monster round was skipped every second step; in a fight 2 cards were played in one turn. NOT tested: on the map with monsters in view.",
            "effect_vi": "\"Tốc độ x2\" (bật / tắt): game không có tốc độ đi bộ. Trên bản đồ quái chỉ di chuyển mỗi bước thứ hai, nên bạn có thêm một bước đi cho mỗi vòng quái; trong trận đánh bài bạn được đánh 2 thẻ ở lượt đầu của mỗi vòng. Một lượt bị đóng sau 6 thẻ (khi bật F3, thẻ không rời khỏi tay). Đã thấy: trên bản đồ vòng quái bị bỏ qua mỗi bước thứ hai; trong trận đánh được 2 thẻ trong một lượt. CHƯA thử: trên bản đồ khi có quái trong tầm nhìn."
          },
          {
            "key": "F6",
            "effect": "Show the whole level (toggle): the map and the monsters of the level are revealed, again every second or so. Seen: 2267 tiles revealed, the mini map grew and a monster showed up on screen. NOT checked: item markers, dark levels and secret rooms.",
            "effect_vi": "Hiện toàn bộ màn chơi (bật / tắt): bản đồ và quái của màn được hé lộ, lặp lại mỗi giây hoặc hơn. Đã thấy: 2267 ô được hé lộ, mini map lớn ra và một con quái hiện trên màn hình. CHƯA kiểm tra: dấu vật phẩm, màn tối và phòng bí mật."
          },
          {
            "key": "F8",
            "effect": "Full heal (press). Seen: the toast appeared (scratch copy and the real folder menu). NOT tested: healing from low health.",
            "effect_vi": "Hồi đầy máu (bấm một lần). Đã thấy: thông báo hiện ra (bản sao thử và menu ở thư mục game thật). CHƯA thử: hồi máu từ lúc máu thấp."
          },
          {
            "key": "F12",
            "effect": "Write a status block to SpaceGrunts2Trainer\\spacegrunts2_trainer.log. Seen: the log gets the block (scratch copy and the real folder).",
            "effect_vi": "Ghi khối trạng thái vào SpaceGrunts2Trainer\\spacegrunts2_trainer.log. Đã thấy: log có thêm khối đó (bản sao thử và thư mục game thật)."
          }
        ],
        "store": "GOG",
        "gameBuild": "GOG build v2.0.1b (spacegrunts2.dat SHA-256 0E32B249...DCCB27, Java 8u262, libGDX 1.11.0)",
        "gameBuild_vi": "Bản GOG v2.0.1b (spacegrunts2.dat SHA-256 0E32B249...DCCB27, Java 8u262, libGDX 1.11.0)",
        "tested": "Tried in the game with real keyboard events, reading the log, the HUD or a screenshot: on a scratch copy of the GOG build (GOG Galaxy running, windowed, character Roak, level 1). In the real folder: install, hook, the F9 menu and F1 to F6, F8, F12 pressed and logged; that start stayed on the main menu, so the in-level effects were seen on the scratch copy only. Seen: F9 menu over the game; F1 forced hit of 50 wiped (999 to 949 to 999), one real monster hit (1 damage) absorbed, switch-off gave 24/24, and the level-end save held real values (energy 24, level 2, skill points 1); F2 level 1 to 2, skill points 0 to 1; F3 all 32 deck cards at 999, both keys on, a played card stayed in hand; F4 Teleport and Beam Out in the next fight's hand, Beam Out ended the fight and stayed in hand; F5 monster round skipped every second step, 2 cards in one fight turn; F6 2267 tiles revealed; F8 toast; F12 log block. A crash found with F3 + F5 (more than 8 cards in one turn) was fixed: a turn closes after 6 cards. NOT tested: god mode in a long fight against strong monsters, floor hazards (acid, fire) and traps; saving and loading a cheated run; where the Teleport card lands the hero; F5 on the map with monsters in view; healing from low health with F8; F6 item markers, dark levels and secret rooms; mouse clicks on the overlay menu; a level in the real folder; fullscreen; other characters (only Roak); later levels and other planets; challenges and the daily game; GOG Galaxy closed; starting from the Galaxy shortcut; a game controller; Steam build; other game versions; long sessions; the newsletter dialog on quit (every run ended by process kill).",
        "tested_vi": "Đã thử trong game bằng sự kiện bàn phím thật, đọc log, HUD hoặc ảnh chụp màn hình: trên một bản sao thử của bản GOG (GOG Galaxy đang chạy, cửa sổ, nhân vật Roak, màn 1). Trong thư mục game thật: cài đặt, hook, menu F9 và F1 đến F6, F8, F12 đã nhấn và có ghi log; lần mở đó dừng ở menu chính, nên hiệu ứng trong màn chỉ thấy trên bản sao thử. Đã thấy: menu F9 hiện đè lên game; F1 chặn đòn ép buộc 50 sát thương (999 xuống 949 rồi về 999), một đòn thật của quái (1 sát thương) bị hấp thụ, tắt đi trả lại 24/24, và lần lưu cuối màn giữ giá trị thật (energy 24, cấp 2, điểm kỹ năng 1); F2 cấp 1 lên 2, điểm kỹ năng 0 lên 1; F3 cả 32 thẻ trong bộ bài ở 999, cả hai chìa bật, thẻ đã đánh vẫn ở trong tay; F4 thẻ Teleport và Beam Out có trong tay ở trận sau, Beam Out kết thúc trận và vẫn ở trong tay; F5 vòng quái bị bỏ qua mỗi bước thứ hai, đánh 2 thẻ trong một lượt; F6 2267 ô được hé lộ; F8 thông báo hiện ra; F12 khối log. Một lỗi crash tìm thấy khi bật F3 + F5 (hơn 8 thẻ trong một lượt) đã được sửa: một lượt đóng sau 6 thẻ. CHƯA thử: bất tử trong trận dài với quái mạnh, bẫy sàn (axit, lửa) và các loại bẫy; lưu và nạp lại save đã gian lận; nhân vật đáp xuống đâu sau thẻ Teleport; F5 trên bản đồ khi có quái trong tầm nhìn; hồi máu từ lúc máu thấp bằng F8; dấu vật phẩm, màn tối và phòng bí mật của F6; bấm chuột vào menu lớp phủ; một màn chơi trong thư mục game thật; toàn màn hình; nhân vật khác (chỉ có Roak); các màn sau và hành tinh khác; thử thách và game hằng ngày; tắt GOG Galaxy; mở từ shortcut Galaxy; tay cầm; bản Steam; phiên bản game khác; chơi lâu; hộp thoại bản tin khi thoát (mọi lần chạy đều kết thúc bằng cách tắt tiến trình).",
        "warnings": [
          "Only the GOG build v2.0.1b is supported (spacegrunts2.dat SHA-256 0E32B249...DCCB27). The installer refuses any other spacegrunts2.dat, an unknown config.json layout, and refuses to run while the game is running. Steam builds and other versions were not tested.",
          "Cheated values (skill points, level, cards at the 999 count) are written into your saved run when a level ends. F1 pauses near a level exit so the saved health is real. Back up %APPDATA%\\SpaceGrunts2 and %USERPROFILE%\\.prefs\\SpaceGrunts2svg1 first if you care about your progress.",
          "With F3 on, cards never leave your hand, so a long chain of \"+1 card\" cards could fill the game's 8 card slots. With F3 and F5 on, the trainer closes your turn after 6 cards (card cap at 6 per turn) to stop a crash.",
          "A GOG Galaxy repair or update restores config.json and both packs stop loading. Run Install.bat again.",
          "The game shows its own newsletter pop-up (an e-mail sign-up box) on the third normal exit and waits until you close it. This is the game's behaviour; the trainer leaves it alone.",
          "God mode in long fights and against hazards, the Teleport card landing place, F5 with monsters in view, F6 item markers and fullscreen are NOT tested. Single-player only, use at your own risk."
        ],
        "warnings_vi": [
          "Chỉ hỗ trợ bản GOG v2.0.1b (spacegrunts2.dat SHA-256 0E32B249...DCCB27). Trình cài từ chối mọi spacegrunts2.dat khác, cấu trúc config.json lạ, và từ chối chạy khi game đang chạy. Bản Steam và các phiên bản khác chưa được thử.",
          "Giá trị đã gian lận (điểm kỹ năng, cấp độ, thẻ ở mức 999) được ghi vào save của lượt chơi khi kết thúc một màn. F1 tạm dừng gần lối ra nên máu được lưu là máu thật. Hãy sao lưu %APPDATA%\\SpaceGrunts2 và %USERPROFILE%\\.prefs\\SpaceGrunts2svg1 trước nếu bạn quan tâm tiến độ.",
          "Khi bật F3, thẻ không rời khỏi tay, nên một chuỗi thẻ \"+1 thẻ\" dài có thể lấp đầy 8 ô thẻ của game. Khi bật cả F3 và F5, trainer đóng lượt sau 6 thẻ (giới hạn 6 thẻ mỗi lượt) để tránh bị crash.",
          "GOG Galaxy sửa chữa hoặc cập nhật game sẽ trả config.json về bản gốc và cả hai gói ngừng nạp. Hãy chạy lại Install.bat.",
          "Game tự hiện hộp đăng ký bản tin (hộp đăng ký e-mail) ở lần thoát bình thường thứ ba và chờ đến khi bạn đóng. Đây là hành vi của game; trainer không đụng tới.",
          "Bất tử trong trận dài và trước bẫy, nơi nhân vật đáp xuống sau thẻ Teleport, F5 khi có quái trong tầm nhìn, dấu vật phẩm của F6 và toàn màn hình CHƯA được thử. Chỉ dùng chơi đơn, tự chịu rủi ro."
        ],
        "install": [
          "Close the game, then download the ZIP and extract it anywhere (keep all files together).",
          "Run Install.bat. It finds the game through the GOG registry key, or drag the game folder (the one with spacegrunts2.exe) onto Install.bat. It checks spacegrunts2.dat and refuses any build other than GOG v2.0.1b.",
          "Start the game as usual (GOG Galaxy shortcut or spacegrunts2.exe) and press F9 for the trainer menu. The effect keys work while you play a level (F2 on the map, F4 and the card effects in a fight).",
          "Back up your save first (see the warnings)."
        ],
        "install_vi": [
          "Đóng game, rồi tải tệp ZIP và giải nén ở bất kỳ đâu (giữ các tệp cùng nhau).",
          "Chạy Install.bat. Nó tìm thư mục game qua khóa registry của GOG, hoặc bạn kéo thả thư mục game (thư mục có spacegrunts2.exe) lên Install.bat. Nó kiểm tra spacegrunts2.dat và từ chối mọi bản khác GOG v2.0.1b.",
          "Mở game như bình thường (shortcut GOG Galaxy hoặc spacegrunts2.exe) rồi nhấn F9 để mở menu trainer. Các phím hiệu ứng có tác dụng khi bạn đang chơi trong màn (F2 trên bản đồ, F4 và hiệu ứng thẻ trong trận đánh bài).",
          "Hãy sao lưu save trước (xem phần cảnh báo)."
        ],
        "uninstall": "Close the game and run Uninstall.bat. It removes only the trainer (SpaceGrunts2Trainer.jar, the SpaceGrunts2Trainer folder and its entry in config.json) and leaves the Vietnamese pack as it is. Saves are never touched, so cheated values already written to your save stay in the save.",
        "uninstall_vi": "Đóng game rồi chạy Uninstall.bat. Nó chỉ gỡ trainer (SpaceGrunts2Trainer.jar, thư mục SpaceGrunts2Trainer và mục của nó trong config.json) và giữ nguyên gói Việt hóa. Save không bao giờ bị đụng tới, nên các giá trị đã gian lận ghi vào save vẫn nằm trong save.",
        "pack": {
          "version": "v1.0.0",
          "url": "https://github.com/drak905/Drake-Trainer/raw/main/packages/SpaceGrunts2-Vietnamese-v1.zip",
          "summary": "Vietnamese text for Space Grunts II v2.0.1b (GOG build, game id 1682258648). There is no language menu: once the pack is installed, the game shows Vietnamese, and F11 switches between Vietnamese and English at any time (the choice is kept for the next start). The pack is one file, SpaceGrunts2VI.jar, put at the front of classPath in config.json; spacegrunts2.exe, spacegrunts2.dat and jre are not changed and mainClass is left alone. The game draws text with TrueType fonts that have no Vietnamese letters, so the pack replaces the four font files with Tiny5, a pixel font (SIL Open Font License 1.1, Gissio) cut to the right pixel size; the licence file is kept in the pack. All 444 text entries of the game are translated (399 with text, 45 empty in the original), plus 199 hard-coded texts and 9 rules / 42 fragments for texts the game builds (counters, damage lines, play time). Hero and monster names stay English. Seen in the game (scratch copy, 1920x1080): the game news box, title and main menu, play menu, character select, customize screen, first tutorial boxes, HUD and empty inventory, pause menu with the card list and card descriptions, a card battle, statistics, codex menu and deck page, options, graphics page, keyboard setup, the first credits page, and F11 to English and back in the main menu. In the real folder with the trainer installed, the Vietnamese main menu, the trainer F9 menu and F11 were all seen in one game. NOT seen: the game over and death screen, leaderboards, the daily run, the Alien Research and Entities codex pages, the audio page, gamepad and touch setup, the rest of the credits pages, Steam / online screens, later tutorials and chapters, and F11 inside a level. Text inside pictures (the logo, \"Lvl\" on the hero card, card art) and the trainer menu stay English. The 5 px card text is readable at 1080p and small at 720p. Works together with the trainer in either install order (sandbox test, 0 failures, also with the real trainer installer). GOG build v2.0.1b only (spacegrunts2.dat SHA-256 0E32B249...DCCB27). A GOG Galaxy repair or update restores config.json: run Install.bat again. Uninstall.bat was tested in the sandbox, not on the real folder. The game shows its own newsletter pop-up when you quit; the pack leaves it alone. Machine-assisted translation, not read by a native speaker.",
          "summary_vi": "Chữ tiếng Việt cho Space Grunts II v2.0.1b (bản GOG, game id 1682258648). Game không có menu ngôn ngữ: cài gói xong là game hiện tiếng Việt, và F11 chuyển qua lại giữa tiếng Việt và tiếng Anh bất cứ lúc nào (lựa chọn được nhớ cho lần mở sau). Gói chỉ có một tệp, SpaceGrunts2VI.jar, đặt ở đầu classPath trong config.json; spacegrunts2.exe, spacegrunts2.dat và thư mục jre không bị sửa và mainClass giữ nguyên. Game vẽ chữ bằng phông TrueType không có chữ tiếng Việt, nên gói thay bốn tệp phông bằng Tiny5, một phông pixel (SIL Open Font License 1.1, Gissio) đã cắt đúng cỡ điểm ảnh; tệp giấy phép được giữ trong gói. Cả 444 mục chữ của game đều được dịch (399 mục có chữ, 45 mục trống trong bản gốc), cùng 199 câu viết sẵn trong mã và 9 quy tắc / 42 đoạn cho chữ game tự ghép (số đếm, dòng sát thương, thời gian chơi). Tên nhân vật và quái vật giữ tiếng Anh. Đã thấy trong game (bản sao thử, 1920x1080): hộp tin tức của game, màn hình chờ và menu chính, menu Chơi, chọn nhân vật, màn tùy chỉnh, các khung hướng dẫn đầu, giao diện trong màn và kho đồ trống, menu tạm dừng với danh sách thẻ và mô tả thẻ, một trận đấu thẻ, thống kê, menu và trang bộ bài của bách khoa, tùy chọn, trang đồ họa, cài đặt phím, trang đầu phần giới thiệu tác giả, và F11 sang tiếng Anh rồi về lại ở menu chính. Trong thư mục game thật có cài trainer, menu chính tiếng Việt, menu F9 của trainer và F11 đều hiện trong cùng một game. CHƯA thấy: màn game over và chết, bảng xếp hạng, ván hằng ngày, trang Nghiên cứu quái vật và Thực thể của bách khoa, trang âm thanh, cài đặt tay cầm và cảm ứng, các trang còn lại của phần giới thiệu, màn Steam / trực tuyến, các hướng dẫn và chương về sau, và F11 ngay trong màn chơi. Chữ nằm trong hình (logo, \"Lvl\" trên thẻ nhân vật, hình thẻ) và menu trainer vẫn là tiếng Anh. Chữ thẻ 5 px đọc được ở 1080p và nhỏ ở 720p. Dùng chung được với trainer theo thứ tự cài nào cũng được (thử trong sandbox, 0 lỗi, cả với trình cài trainer thật). Chỉ bản GOG v2.0.1b (spacegrunts2.dat SHA-256 0E32B249...DCCB27). GOG Galaxy sửa chữa hoặc cập nhật game sẽ trả config.json về bản gốc: hãy chạy lại Install.bat. Uninstall.bat đã thử trong sandbox, chưa thử trên thư mục game thật. Game tự hiện hộp đăng ký bản tin khi thoát; gói không đụng tới. Bản dịch có hỗ trợ máy, chưa có người Việt bản ngữ đọc lại."
        }
      },
      {
        "id": "treasure-of-nadia",
        "title": "Treasure of Nadia",
        "version": "v1.0.0",
        "engine": "RPG Maker MV / NW.js",
        "injection": "Plugin (DrakeTrainer.js) + one line in www\\js\\plugins.js",
        "thumbnail": "assets/thumbnails/treasure-of-nadia.jpg",
        "downloadUrl": "https://github.com/drak905/Drake-Trainer/raw/main/packages/Nadia-Trainer-v1.zip",
        "repoFolder": "trainers/44.Treasure-of-Nadia",
        "hasTranslation": true,
        "translationName": "Vietnamese v1.0.0",
        "tags": [
          "Adventure",
          "RPG Maker MV",
          "18+",
          "In-Game Menu",
          "Has Translation"
        ],
        "description": "Portable in-game trainer for Treasure of Nadia (GOG build, game id 1592693763, versionId 25067903; RPG Maker MV 1.6.1 on NW.js 0.29; an 18+ adult game). The trainer is one plugin file, www\\js\\plugins\\DrakeTrainer.js, plus DrakeTrainer.ini and one line at the end of www\\js\\plugins.js. Game.exe, package.json, www\\data, www\\img, the game's own scripts and the fonts are not changed, and the trainer makes no network calls. Press F1 for the menu. F2 to F5 belong to the game, so the trainer uses F1 and F6 to F12 (every key can be changed in the ini). The game has no health, no fights and no jumping, so there is no real god mode or jump: one no-clip key (F11) stands in for both. Writes only the money variable, the counts of items you already own, and engine hooks for speed and no-clip; it never writes a game switch. Tried with real key presses on a scratch copy of the GOG build (values read back from the running game). In the real folder the trainer loaded together with a Vietnamese pack, the menu showed in Vietnamese, and F1, F6, F10, F11 and F12 were pressed and logged; the in-game effects were seen on the scratch copy only. Works with the Vietnamese pack in either install order (both use the same plugins.js merge code; 29 of 29 installer checks and 35 of 35 merge checks on a fake folder).",
        "description_vi": "Trainer chạy ngay trong game cho Treasure of Nadia (bản GOG, game id 1592693763, versionId 25067903; RPG Maker MV 1.6.1 trên NW.js 0.29; game người lớn 18+). Trainer là một file plugin www\\js\\plugins\\DrakeTrainer.js, cùng DrakeTrainer.ini và một dòng ở cuối www\\js\\plugins.js. Game.exe, package.json, www\\data, www\\img, các script gốc của game và font không bị sửa, và trainer không gọi mạng. Nhấn F1 để mở menu. F2 đến F5 là của game, nên trainer dùng F1 và F6 đến F12 (mọi phím đổi được trong ini). Game không có máu, không có chiến đấu và không có nhảy, nên không có bất tử hay nhảy thật: một phím xuyên tường (F11) thay cho cả hai. Trainer chỉ ghi biến tiền, số vật phẩm bạn đang có và các hook của engine cho tốc độ và xuyên tường; không bao giờ ghi công tắc (switch) của game. Đã thử bằng phím thật trên một bản sao của bản GOG (giá trị đọc lại từ game đang chạy). Trong thư mục game thật trainer nạp được cùng một gói Việt hóa, menu hiện bằng tiếng Việt, và F1, F6, F10, F11, F12 đã nhấn và có ghi log; hiệu ứng trong game chỉ thấy trên bản sao thử. Dùng chung được với gói Việt hóa theo cả hai thứ tự cài (hai gói dùng cùng một đoạn mã gộp plugins.js; 29 trên 29 kiểm tra của trình cài và 35 trên 35 kiểm tra mã gộp trên thư mục giả).",
        "features": [
          "In-game menu (F1)",
          "Add money (F6): +10,000 per press",
          "Unlimited money (F7)",
          "Unlimited items (F8): owned items kept at 99",
          "Move speed x2 (F9)",
          "Show items on the map (F10)",
          "No-clip (F11): stands in for god mode and jump, the game has no health, fights or jumping",
          "Menu language English / Tiếng Việt (F12)"
        ],
        "features_vi": [
          "Menu trong game (F1)",
          "Thêm tiền (F6): +10.000 mỗi lần bấm",
          "Tiền không giới hạn (F7)",
          "Vật phẩm không giới hạn (F8): vật phẩm đang có được giữ ở 99",
          "Tốc độ di chuyển x2 (F9)",
          "Hiện vật phẩm trên bản đồ (F10)",
          "Xuyên tường (F11): thay cho bất tử và nhảy, game không có máu, chiến đấu hay nhảy",
          "Ngôn ngữ menu English / Tiếng Việt (F12)"
        ],
        "hotkeys": [
          {
            "key": "F1",
            "effect": "Show / hide the trainer menu. Seen: the menu and a status line drawn over the game at the normal window size.",
            "effect_vi": "Hiện / ẩn menu trainer. Đã thấy: menu và dòng trạng thái vẽ đè lên game ở cỡ cửa sổ bình thường."
          },
          {
            "key": "F6",
            "effect": "Add money (press): +10,000 per press (the game's limit is 99,999,999). Seen: money 0 to 10,000, and the money text of the HUD became $10,000.",
            "effect_vi": "Thêm tiền (bấm một lần): +10.000 mỗi lần bấm (giới hạn của game là 99.999.999). Đã thấy: tiền 0 lên 10.000, và chuỗi tiền của HUD thành $10,000."
          },
          {
            "key": "F7",
            "effect": "Unlimited money (toggle): money is raised back to 9,999,999 whenever it drops below. Seen: money set to 0 was back at 9,999,999 within a second; after switching off, money stayed where it was. NOT tested: every shop.",
            "effect_vi": "Tiền không giới hạn (bật / tắt): tiền được nâng lại lên 9.999.999 mỗi khi thấp hơn. Đã thấy: tiền đặt về 0 được nâng lên 9.999.999 trong chưa đầy một giây; tắt đi thì tiền giữ nguyên. CHƯA thử: mọi cửa hàng."
          },
          {
            "key": "F8",
            "effect": "Unlimited items (toggle): items you already own are kept at 99. It never gives new items; key items and hidden items are left alone (ini setting). Seen: owned counts 3 and 2 became 99 and 99, an item not owned stayed 0, a key item and a hidden item stayed 2, after 60 were taken away the count was back at 99 within 1.5 s, and after switching off 39 stayed 39. NOT tested: the ini setting that includes key items.",
            "effect_vi": "Vật phẩm không giới hạn (bật / tắt): vật phẩm bạn đang có được giữ ở 99. Không bao giờ thêm vật phẩm mới; vật phẩm quan trọng và vật phẩm ẩn được để yên (cài trong ini). Đã thấy: số đang có 3 và 2 thành 99 và 99, vật phẩm chưa có vẫn là 0, một vật phẩm quan trọng và một vật phẩm ẩn vẫn là 2, sau khi bị trừ 60 số lượng về lại 99 trong 1,5 giây, và tắt đi thì 39 vẫn là 39. CHƯA thử: mục ini gồm cả vật phẩm quan trọng."
          },
          {
            "key": "F9",
            "effect": "Move speed x2 (toggle): player only, on the map, not during events and scenes. Seen: distance per frame 0.0625 to 0.125; the hero moved 3.75 tiles in one second without the trainer and 7.5 with it. NOT tested: during events (the code skips them).",
            "effect_vi": "Tốc độ di chuyển x2 (bật / tắt): chỉ cho nhân vật trên bản đồ, không áp dụng khi đang có sự kiện hay cảnh. Đã thấy: quãng đường mỗi khung hình 0,0625 lên 0,125; nhân vật đi 3,75 ô trong một giây khi không bật và 7,5 ô khi bật. CHƯA thử: trong lúc có sự kiện (mã bỏ qua chúng)."
          },
          {
            "key": "F10",
            "effect": "Show items on the map (toggle): a yellow \"!\" over every event on the current map that still gives an item; the menu shows the count. Hidden while an event runs. Seen: one map, 6 markers on the 6 item events found. NOT tested: other maps and items given through script chains deeper than two common events. Markers can also show story items.",
            "effect_vi": "Hiện vật phẩm trên bản đồ (bật / tắt): dấu \"!\" vàng trên mọi sự kiện của bản đồ hiện tại còn cho vật phẩm; menu hiện số lượng. Ẩn khi đang có sự kiện. Đã thấy: một bản đồ, 6 dấu đặt đúng tại 6 sự kiện vật phẩm tìm thấy. CHƯA thử: các bản đồ khác và vật phẩm cho từ chuỗi script sâu hơn hai sự kiện chung. Dấu cũng có thể hiện cả vật phẩm cốt truyện."
          },
          {
            "key": "F11",
            "effect": "No-clip (toggle, off by default): walk through walls and objects. It stands in for god mode and jump, because the game has no health, fights or jumping. Seen: at a wall the hero moved 0 tiles without it and 2.9 tiles through with it; put inside a wall and switched off, the hero was moved one tile to a free tile.",
            "effect_vi": "Xuyên tường (bật / tắt, mặc định tắt): đi xuyên tường và vật cản. Phím này thay cho bất tử và nhảy, vì game không có máu, chiến đấu hay nhảy. Đã thấy: tại tường nhân vật đi 0 ô khi tắt và 2,9 ô xuyên qua khi bật; đặt vào trong tường rồi tắt, nhân vật được chuyển một ô sang ô trống."
          },
          {
            "key": "F12",
            "effect": "Switch the menu language between English and Tiếng Việt (saved in the ini). Seen: all menu text switches to Vietnamese and back, with accents.",
            "effect_vi": "Đổi ngôn ngữ menu giữa English và Tiếng Việt (lưu trong ini). Đã thấy: toàn bộ chữ trong menu đổi sang tiếng Việt và ngược lại, có dấu."
          }
        ],
        "store": "GOG",
        "gameBuild": "GOG build 1592693763 (versionId 25067903, rpg_core.js SHA-256 9020B78D...AF7C5B, RPG Maker MV 1.6.1, NW.js 0.29)",
        "gameBuild_vi": "Bản GOG 1592693763 (versionId 25067903, rpg_core.js SHA-256 9020B78D...AF7C5B, RPG Maker MV 1.6.1, NW.js 0.29)",
        "tested": "Tried on a scratch copy of the GOG build: a new game started by a test script, real key presses sent to the game window, values read back from the running game. Seen: the plugin loads in NW.js 0.29 and the menu and status line draw over the game; F10, F11 and F12 reach the game page; F6 money 0 to 10,000; F7 money set to 0 raised to 9,999,999 within a second; F8 owned items 3 and 2 became 99 and 99 and an item not owned stayed 0; F9 0.0625 to 0.125 distance per frame, 3.75 against 7.5 tiles per second; F10 6 markers on one map; F11 0 against 2.9 tiles at a wall; F12 menu text in both languages. Real folder: installed with install.ps1 together with a Vietnamese pack, then one real start. The trainer loaded, the menu showed on the title screen in Vietnamese, and F1, F6, F10, F11 and F12 were pressed and logged. The trainer ignores game features on the title screen on purpose. Game.exe, package.json and rpg_core.js were unchanged, plugins.js listed DrakeVI then DrakeTrainer, and the saves folder was the same afterwards. NOT tested: overlay position in full screen (F4) and stretch (F3) mode; mouse or gamepad; saving and loading with a feature on; long play; speed during events; unlimited money in every shop; markers on every map and for items given through script chains deeper than two common events; the ini setting that includes key items; money and item gates in a real playthrough; starting from the GOG Galaxy shortcut; other game versions.",
        "tested_vi": "Đã thử trên một bản sao của bản GOG: game mới do script thử khởi động, phím thật được gửi vào cửa sổ game, giá trị đọc lại từ game đang chạy. Đã thấy: plugin nạp trong NW.js 0.29, menu và dòng trạng thái vẽ đè lên game; F10, F11 và F12 đến được trang game; F6 tiền 0 lên 10.000; F7 tiền đặt về 0 được nâng lên 9.999.999 trong chưa đầy một giây; F8 vật phẩm đang có 3 và 2 thành 99 và 99, vật phẩm chưa có vẫn là 0; F9 quãng đường mỗi khung hình 0,0625 lên 0,125, 3,75 so với 7,5 ô mỗi giây; F10 6 dấu trên một bản đồ; F11 0 so với 2,9 ô tại một bức tường; F12 chữ menu ở cả hai ngôn ngữ. Thư mục game thật: đã cài bằng install.ps1 cùng một gói Việt hóa, rồi chạy thật một lần. Trainer nạp được, menu hiện ở màn hình tiêu đề bằng tiếng Việt, và F1, F6, F10, F11, F12 đã nhấn và có ghi log. Ở màn hình tiêu đề trainer cố ý bỏ qua các tính năng game. Game.exe, package.json và rpg_core.js không đổi, plugins.js liệt kê DrakeVI rồi DrakeTrainer, và thư mục save giống như trước. CHƯA thử: vị trí menu khi toàn màn hình (F4) và kéo giãn (F3); chuột hoặc tay cầm; lưu và nạp save khi đang bật chức năng; chơi lâu; tốc độ trong lúc có sự kiện; tiền không giới hạn ở mọi cửa hàng; dấu vật phẩm ở mọi bản đồ và với vật phẩm cho từ chuỗi script sâu hơn hai sự kiện chung; mục ini gồm cả vật phẩm quan trọng; các điều kiện tiền và vật phẩm khi chơi thật; mở từ shortcut GOG Galaxy; phiên bản game khác.",
        "warnings": [
          "Only the GOG build with versionId 25067903 is supported (www\\js\\rpg_core.js SHA-256 9020B78D...AF7C5B). The installer refuses any other build, an unknown plugins.js layout, and a running game. Other versions and Steam were not tested.",
          "Saves: the game saves what the trainer changed (money, item counts, and anything you reach early with no-clip). Back up your saves first. They are in %LOCALAPPDATA%\\User Data\\Default, a folder shared by every NW.js game that has no name set.",
          "Story: no-clip can take you to places before the story opens them. The trainer never writes a game switch, but a scene you skip past may not play. Pickup markers also show story items.",
          "Money and items: money only goes up, and only to the limits above. Some events check for exact money or item counts. If a quest stops, switch the trainer feature off.",
          "A GOG Galaxy repair or a game update restores plugins.js and removes the trainer line. Run Install.bat again.",
          "Not tested: full screen and stretch overlay position, gamepad, saving and loading with a feature on, long play and speed during events. Single-player only, use at your own risk."
        ],
        "warnings_vi": [
          "Chỉ hỗ trợ bản GOG có versionId 25067903 (www\\js\\rpg_core.js SHA-256 9020B78D...AF7C5B). Trình cài từ chối mọi bản khác, cấu trúc plugins.js lạ, và từ chối chạy khi game đang chạy. Các phiên bản khác và bản Steam chưa được thử.",
          "Save game: game lưu những gì trainer đã đổi (tiền, số vật phẩm, và những nơi bạn đến sớm nhờ xuyên tường). Hãy sao lưu save trước. Save nằm trong %LOCALAPPDATA%\\User Data\\Default, thư mục dùng chung cho mọi game NW.js không đặt tên.",
          "Cốt truyện: xuyên tường có thể đưa bạn đến nơi trước khi cốt truyện mở. Trainer không bao giờ ghi công tắc (switch) của game, nhưng một cảnh bị bỏ qua có thể không chạy. Dấu vật phẩm cũng hiện cả vật phẩm cốt truyện.",
          "Tiền và vật phẩm: tiền chỉ tăng, và chỉ đến các mức trên. Một số sự kiện kiểm tra đúng số tiền hay số vật phẩm. Nếu nhiệm vụ bị kẹt, hãy tắt chức năng của trainer.",
          "GOG Galaxy sửa chữa hoặc bản cập nhật game sẽ khôi phục plugins.js và làm mất dòng của trainer. Hãy chạy lại Install.bat.",
          "CHƯA thử: vị trí menu khi toàn màn hình và kéo giãn, tay cầm, lưu và nạp save khi đang bật chức năng, chơi lâu và tốc độ trong lúc có sự kiện. Chỉ dùng chơi đơn, tự chịu rủi ro."
        ],
        "install": [
          "Close the game, then download the ZIP and extract it anywhere (keep all files together).",
          "Run Install.bat. It finds the game through the GOG registry key. If it does not, drag the game folder (the one with Game.exe) onto Install.bat. It checks the game version and refuses any other build.",
          "Start the game as usual (GOG Galaxy or Game.exe) and press F1 for the trainer menu.",
          "Back up your saves first (see the warnings)."
        ],
        "install_vi": [
          "Đóng game, rồi tải tệp ZIP và giải nén ở bất kỳ đâu (giữ các tệp cùng nhau).",
          "Chạy Install.bat. Nó tìm thư mục game qua khóa registry của GOG. Nếu không tìm thấy, kéo thả thư mục game (thư mục có Game.exe) lên Install.bat. Nó kiểm tra phiên bản game và từ chối mọi bản khác.",
          "Mở game như bình thường (GOG Galaxy hoặc Game.exe) rồi nhấn F1 để mở menu trainer.",
          "Hãy sao lưu save trước (xem phần cảnh báo)."
        ],
        "uninstall": "Close the game and run Uninstall.bat. It removes only the trainer (the plugin, the ini and its line in plugins.js) and leaves the Vietnamese pack as it is. Saves are never touched, so money and item counts already written to your save stay in the save.",
        "uninstall_vi": "Đóng game rồi chạy Uninstall.bat. Nó chỉ gỡ trainer (plugin, tệp ini và dòng của nó trong plugins.js) và giữ nguyên gói Việt hóa. Save không bao giờ bị đụng tới, nên tiền và số vật phẩm đã ghi vào save vẫn nằm trong save.",
        "pack": {
          "version": "v1.0.0",
          "url": "https://github.com/drak905/Drake-Trainer/raw/main/packages/Nadia-Vietnamese-v1.zip",
          "summary": "Vietnamese text for Treasure of Nadia (GOG build, versionId 25067903; 18+ adult game). A plugin (DrakeVI.js) and a text table swap English text for Vietnamese while the game runs. No game data file is edited, so saves are not changed. The game font GameFont is pointed to mplus-1m-regular.ttf, which already ships with the game and has all Vietnamese letters (the original gamefont.css is kept as .orig). Covers menus, options, system terms, item names, places, hints, answer choices and message boxes: 8,025 English words in 1,332 lines. Story talk stays English in this pack, and so do text inside pictures, voices, videos, character names and a few menu and shop titles; a line with no translation shows in English. Seen in the real game folder (Vietnamese on screen): the title menu (new game, continue, options, supporter, credits), the options screen with every row and ON/OFF, and the first question with Yes/No choices. These screen checks were made with the build before a few menu lines were left out of the public table. NOT seen: phone, hints, item screens, shops, crafting, the map screen, the credits, saving and loading, letters and diaries that switch fonts (the plugin swaps them to the game font), and very long lines (the box should open a second page). Installs on top of the trainer or under it, in either order (sandbox installer checks: 32 of 32, also run on the final public pack). Uninstall.bat puts plugins.js and gamefont.css back byte for byte. A GOG Galaxy repair restores them: run Install.bat again. Machine-assisted translation, not proofread by a person.",
          "summary_vi": "Chữ tiếng Việt cho Treasure of Nadia (bản GOG, versionId 25067903; game người lớn 18+). Một plugin (DrakeVI.js) cùng một bảng chữ thay chữ Anh bằng chữ Việt khi đang chơi. Không sửa file dữ liệu nào của game, nên file save không đổi. Phông GameFont được trỏ sang mplus-1m-regular.ttf, đã có sẵn trong game và đủ dấu tiếng Việt (gamefont.css gốc được giữ thành .orig). Gói dịch menu, tùy chọn, thuật ngữ hệ thống, tên vật phẩm, địa điểm, gợi ý, lựa chọn trả lời và hộp thoại: 8,025 từ Anh trong 1,332 dòng. Lời thoại cốt truyện vẫn là tiếng Anh trong gói này, cũng như chữ trong ảnh, giọng nói, video, tên nhân vật và vài tên mục menu và cửa hàng; dòng nào chưa có bản dịch sẽ hiện tiếng Anh. Đã thấy trên màn hình trong thư mục game thật (tiếng Việt): menu đầu (game mới, tiếp tục, tùy chọn, ủng hộ, credits), màn Tùy chọn đủ các dòng và ON/OFF, và câu hỏi đầu tiên với lựa chọn Có/Không. Các lần xem này làm với bản dựng trước khi vài dòng menu được bỏ khỏi bảng công khai. CHƯA thấy: điện thoại, gợi ý, màn vật phẩm, cửa hàng, chế tạo, bản đồ, credits, lưu và tải game, thư và nhật ký đổi phông (plugin đổi sang phông game), và dòng rất dài (hộp thoại phải mở trang thứ hai). Cài trước hay sau trainer đều được (kiểm tra trình cài trong sandbox: 32 trên 32, cũng chạy trên gói công khai cuối cùng). Uninstall.bat trả plugins.js và gamefont.css về y như cũ. GOG Galaxy sửa chữa sẽ khôi phục chúng: hãy chạy lại Install.bat. Bản dịch có máy hỗ trợ, chưa có người đọc soát."
        }
      },
      {
        "id": "the-smurfs-2-green-stone",
        "title": "The Smurfs 2 - The Prisoner of the Green Stone",
        "version": "v1.0.0",
        "engine": "Unreal Engine 4.27",
        "injection": "UE4SS v4.0.0 Lua Mod (dwmapi.dll)",
        "thumbnail": "assets/thumbnails/the-smurfs-2.jpg",
        "downloadUrl": "https://github.com/drak905/Drake-Trainer/raw/main/packages/Smurfs2-Trainer-v1.zip",
        "repoFolder": "trainers/45.The-Smurfs-2-Green-Stone",
        "hasTranslation": true,
        "translationName": "Vietnamese v1.0.0",
        "tags": [
          "Adventure",
          "Platformer",
          "Action-Adventure",
          "Unreal Engine",
          "UE4SS",
          "In-Game Menu",
          "Has Translation"
        ],
        "description": "Portable UE4SS (v4.0.0) Lua in-game trainer for The Smurfs 2 - The Prisoner of the Green Stone (GOG build 1.03.01, gameId 1906012961, buildId 56997659418857909, Unreal Engine 4.27 x64). Deploys via dwmapi.dll + ue4ss\\Mods\\SM2_Trainer\\Scripts\\*.lua with zero modifications to SM2.exe, SM2-Win64-Shipping.exe, or game .pak files, and includes a draggable mid-right UMG overlay panel toggled with F11 / Insert. Supports God Mode, Add Crystals / Flora Moula, Unlimited Resources floor, Unlimited Jump & Air Dash, 1.5x/2x/3x Move Speed, 3D-to-2D World Item ESP with cluster de-overlap, One-Hit Kill, No Weapon Overheat & Max Signature, Full Heal, and Kill Nearby Enemies. Coexists with the standalone Vietnamese override pak in either install order (verified in automated sandbox round-trip tests and together in-game).",
        "description_vi": "Trainer Lua dùng UE4SS (v4.0.0) chạy ngay trong game cho The Smurfs 2 - The Prisoner of the Green Stone (bản GOG 1.03.01, gameId 1906012961, buildId 56997659418857909, Unreal Engine 4.27 x64). Nạp qua dwmapi.dll + ue4ss\\Mods\\SM2_Trainer\\Scripts\\*.lua, hoàn toàn không sửa SM2.exe, SM2-Win64-Shipping.exe hay file .pak gốc, kèm bảng điều khiển UMG kéo thả ở cạnh phải màn hình (bật/tắt bằng F11 / Insert). Hỗ trợ Bất tử, Cộng Pha Lê / Flora Moula, Giữ tài nguyên không cạn, Nhảy & Lướt trên không vô hạn, Tốc độ di chuyển 1.5x/2x/3x, Đánh dấu vật phẩm 3D ESP, Đánh 1 phát chết, Không quá nhiệt & Đầy kỹ năng Signature, Hồi đầy máu và Diệt quái xung quanh. Dùng chung ổn định với gói Việt hóa độc lập theo bất kỳ thứ tự cài đặt nào.",
        "features": [
          "God Mode (F1): Damage hooks + SetIsInvulnerable & cheat flag",
          "Add Crystals (F2): +10,000 Green Crystals & +50 Flora Moula",
          "Unlimited Crystals & Flora (F3): keeps minimum 99,999 / 999",
          "Unlimited Jump & Air Dash (F4): 99 jumps + instant dash reset",
          "Move Speed cycle (F5): 2.0x -> 3.0x -> 1.5x -> 1.0x OFF",
          "Show All Items on Map ESP (F6): 24 nearest crystals, stones & portals",
          "One-Hit Kill Enemies (F7): scales non-player hits to 999,999",
          "No Overheat & Max Signature (F8): zero MixoSpark heat + full charge",
          "Full Heal & Cool (F9): instant 100% HP, cool weapon & full charge",
          "Kill Nearby Enemies (F10): 35m AoE damage burst",
          "In-Game Panel Toggle (F11 / Insert): show / hide overlay"
        ],
        "features_vi": [
          "Bất tử (F1): chặn sát thương và bật cờ bất tử của SM2HealthComponent",
          "Cộng Pha Lê (F2): +10.000 Pha Lê Xanh & +50 Flora Moula mỗi lần bấm",
          "Pha Lê & Flora vô hạn (F3): tự giữ tối thiểu 99.999 / 999",
          "Nhảy & Lướt vô hạn (F4): 99 lần nhảy + xóa hồi chiêu lướt",
          "Tốc độ di chuyển (F5): chuyển vòng 2.0x -> 3.0x -> 1.5x -> 1.0x (Tắt)",
          "Hiện vật phẩm trên bản đồ ESP (F6): đánh dấu pha lê, đá xanh & cổng quanh bạn",
          "Đánh 1 phát chết (F7): tăng sát thương lên quái thành 999.999",
          "Không quá nhiệt & Đầy Signature (F8): làm mát súng và nạp đầy chiêu",
          "Hồi đầy máu & Làm mát (F9): hồi 100% HP và làm mát ngay lập tức",
          "Diệt quái xung quanh (F10): sát thương phạm vi 35m quanh người chơi",
          "Menu trong game (F11 / Insert): ẩn / hiện bảng điều khiển"
        ],
        "hotkeys": [
          {
            "key": "F1",
            "effect": "God Mode (toggle): blocks incoming damage hooks and enables invulnerability. Verified live: ApplyDamage(25.0) kept HP 80/80 (blocked count 0->1); turning OFF let HP drop to 55.",
            "effect_vi": "Bất tử (bật/tắt): chặn các hook sát thương và bật trạng thái bất tử. Đã kiểm chứng: ApplyDamage(25.0) giữ nguyên máu 80/80 (số lần chặn 0->1); tắt đi máu tụt xuống 55."
          },
          {
            "key": "F2",
            "effect": "Add Crystals (press): adds +10,000 Green Crystals (SoftCurrency) and +50 Flora Moula (HardCurrency). Verified live in L_01_Forest_Master: 999,999 -> 1,009,999 / 1,000,049 on HUD.",
            "effect_vi": "Cộng Pha Lê (bấm): thêm +10.000 Pha Lê Xanh và +50 Flora Moula. Đã thấy tăng trực tiếp trong màn L_01_Forest_Master: 999.999 -> 1.009.999 / 1.000.049."
          },
          {
            "key": "F3",
            "effect": "Unlimited Crystals & Flora (toggle): tops up currencies when below 99,999 / 999 without reducing higher values.",
            "effect_vi": "Pha Lê & Flora vô hạn (bật/tắt): tự bù nếu thấp hơn 99.999 / 999 và không trừ nếu đang cao hơn."
          },
          {
            "key": "F4",
            "effect": "Unlimited Jump & Air Dash (toggle): sets JumpComponent MaxJumps/RemainingJumps to 99 and clears DashComponent cooldown. Verified live: DecreaseRemainingJumps kept 99 jumps; OFF restored MaxJumps=2.",
            "effect_vi": "Nhảy & Lướt vô hạn (bật/tắt): đặt số lần nhảy tối đa 99 và xóa hồi chiêu lướt. Đã kiểm chứng hook giữ 99 nhảy; tắt đi trả về MaxJumps=2."
          },
          {
            "key": "F5",
            "effect": "Move Speed cycle (press): cycles 2.0x -> 3.0x -> 1.5x -> OFF via MaxWalkSpeed & RefreshTotalMoveSpeed hook. Verified live: 545 -> 1090 -> 1635 -> 817.5 -> 545.",
            "effect_vi": "Tốc độ chạy (bấm): xoay vòng 2.0x -> 3.0x -> 1.5x -> Tắt qua MaxWalkSpeed và hook RefreshTotalMoveSpeed. Đã kiểm chứng: 545 -> 1090 -> 1635 -> 817.5 -> 545."
          },
          {
            "key": "F6",
            "effect": "World Item ESP (toggle): projects up to 24 nearest crystals, Green Stones, Big Crystals, Flora spots, hearts and portals onto screen with cluster de-overlap (611-626 candidates found in L_01_Forest_Master).",
            "effect_vi": "Hiện vật phẩm ESP (bật/tắt): chiếu lên màn hình 24 pha lê, đá xanh, Big Crystal, Flora và cổng gần nhất kèm lọc chồng nhãn (tìm thấy 611-626 điểm trong L_01_Forest_Master)."
          },
          {
            "key": "F7",
            "effect": "One-Hit Kill Enemies (toggle): hook sets non-player vulnerable ApplyDamage to 999,999. Hook registered=true; live enemy HP reduction not tested against a spawned enemy.",
            "effect_vi": "Đánh 1 phát chết (bật/tắt): nâng sát thương ApplyDamage lên quái thành 999.999. Hook đã nạp thành công; chưa thử trực tiếp trên quái đang sống trong giao chiến."
          },
          {
            "key": "F8",
            "effect": "No Overheat & Max Signature (toggle): resets MixoSpark overheat via ForceOverheatValue(0.0, false) and keeps Signature ability ready.",
            "effect_vi": "Không quá nhiệt & Đầy Signature (bật/tắt): đặt lại quá nhiệt súng MixoSpark và luôn sẵn sàng kỹ năng Signature."
          },
          {
            "key": "F9",
            "effect": "Full Heal & Cool (press): refills HP to 100%, clears overheat, and charges Signature. Verified live: healed 55 -> 80 HP.",
            "effect_vi": "Hồi đầy máu & Làm mát (bấm): hồi 100% HP, làm mát súng và nạp đầy Signature. Đã kiểm chứng: hồi từ 55 về 80 HP."
          },
          {
            "key": "F10",
            "effect": "Kill Nearby Enemies (press): deals 999,999 damage to SM2EnemyBase actors within 3,500 uu (35m). Not tested on a live enemy encounter.",
            "effect_vi": "Diệt quái xung quanh (bấm): gây 999.999 sát thương trong bán kính 35m. Chưa thử trực tiếp trong trận đánh có quái."
          },
          {
            "key": "F11 / Insert",
            "effect": "Show / Hide Trainer Panel (also supports mouse click/drag when cursor is visible in menus).",
            "effect_vi": "Ẩn / Hiện bảng Trainer (cũng hỗ trợ nhấn chuột và kéo thả tiêu đề khi đang mở menu có con trỏ)."
          }
        ],
        "store": "GOG",
        "gameBuild": "GOG v1.03.01 (gameId 1906012961, buildId 56997659418857909, UE 4.27.2), SM2-Win64-Shipping.exe SHA-256 4ED48419...3D49C0, UE4SS 4.0.0",
        "gameBuild_vi": "Bản GOG 1.03.01 (gameId 1906012961, buildId 56997659418857909, UE 4.27.2), SM2-Win64-Shipping.exe SHA-256 4ED48419...3D49C0, UE4SS 4.0.0",
        "tested": "Verified live alongside the Vietnamese pack in GOG build 1.03.01 windowed (1280x720) with PrintWindow captures and runtime instrumentation in /Game/SM2/Maps/01_Forest/L_01_Forest_Master: all 6 native hooks registered, F1 God Mode blocked injected ApplyDamage(25.0), F9 Full Heal restored 55->80 HP, F2 added +10,000/+50 crystals visibly on HUD, F4 Jump hook preserved 99 jumps and restored 2 when OFF, F5 Speed scaled 545->1090->1635->817.5->545, F6 ESP projected up to 24 de-overlapped markers out of 626 candidates, F8 verified ShootComponent & Signature readiness, and F11 toggled the HUD. Because the automated verification desktop was locked against Win32 SendInput, actions were triggered via the temporary dev instrumentation bridge rather than physical F-key presses. Untested live: F7 OHK and F10 Kill Nearby against spawned SM2EnemyBase enemies (L_01_Forest_Master spawn had 0 active enemies), F3 currency floor below 99,999, and GOG Galaxy overlay launch. Sandbox installer coexistence verified in both install/uninstall orders with 0 leftover files and unchanged vanilla hashes.",
        "tested_vi": "Đã kiểm chứng chạy thật song song cùng gói Việt hóa trên bản GOG 1.03.01 chế độ cửa sổ (1280x720) kèm ảnh chụp PrintWindow và log trong màn /Game/SM2/Maps/01_Forest/L_01_Forest_Master: cả 6 native hook nạp thành công, F1 Bất tử chặn sát thương ApplyDamage(25.0), F9 hồi 55->80 HP, F2 cộng +10.000/+50 pha lê hiển thị trực tiếp trên HUD, F4 giữ 99 lượt nhảy và trả về 2 khi tắt, F5 tốc độ đổi đúng 545->1090->1635->817.5->545, F6 ESP chiếu 24 điểm gần nhất đã lọc chồng từ 626 ứng viên, F8 xác nhận ShootComponent & Signature, F11 ẩn/hiện bảng. Do máy kiểm thử bị khóa màn hình nên Win32 SendInput không vào được cửa sổ, các thao tác trong màn chơi được kích hoạt qua cầu lệnh thử nghiệm tạm thời thay cho phím F vật lý. Chưa kiểm chứng thực tế: F7/F10 hạ quái SM2EnemyBase đang sống (vị trí xuất phát của L_01_Forest_Master không có quái), F3 tự bù khi dưới 99.999, và chạy trực tiếp qua GOG Galaxy client. Đã kiểm thử cài/gỡ chung với gói Việt hóa trong sandbox theo cả hai thứ tự (0 file thừa, giữ nguyên mã băm bản gốc).",
        "warnings": [
          "Offline single-player only. Back up %LOCALAPPDATA%\\SM2\\Saved\\SaveGames before testing.",
          "F2 (Add Crystals) and F3 (Unlimited Resources floor) write into active SM2PlayerState currency, which persists if the game saves afterwards.",
          "Antivirus software may flag dwmapi.dll / UE4SS.dll heuristically."
        ],
        "warnings_vi": [
          "Chỉ dùng chơi đơn ngoại tuyến. Hãy sao lưu %LOCALAPPDATA%\\SM2\\Saved\\SaveGames trước khi dùng.",
          "F2 (Cộng Pha Lê) và F3 (Tiền vô hạn) thay đổi trực tiếp ví trong SM2PlayerState và sẽ được lưu lại nếu game lưu sau đó.",
          "Một số trình diệt virus có thể cảnh báo nhầm dwmapi.dll / UE4SS.dll."
        ],
        "install": [
          "Close The Smurfs 2 if it is running, download and unzip Smurfs2-Trainer-v1.zip anywhere.",
          "Double-click Install.bat. It auto-detects GOG Registry (1906012961) and common GOG/Epic/Steam folders across all drives, or drag your game folder onto Install.bat.",
          "Launch SM2.exe or via GOG Galaxy. Press F11 / Insert anytime to hide or show the mid-right menu."
        ],
        "install_vi": [
          "Đóng game nếu đang mở, tải và giải nén Smurfs2-Trainer-v1.zip ở bất kỳ đâu.",
          "Chạy đúp Install.bat (tự tìm bản GOG qua Registry 1906012961 và các thư mục game phổ biến, hoặc kéo thả thư mục game lên Install.bat).",
          "Mở SM2.exe hoặc qua GOG Galaxy. Bấm F11 / Insert bất kỳ lúc nào để ẩn hoặc hiện bảng điều khiển cạnh phải."
        ],
        "uninstall": "Close the game and run Uninstall.bat. Removes SM2_Trainer cleanly and only removes the UE4SS loader if no other UE4SS mod remains installed. Vanilla game files and the Vietnamese pak are untouched.",
        "uninstall_vi": "Đóng game và chạy Uninstall.bat. Gỡ sạch SM2_Trainer và chỉ xóa bộ nạp UE4SS nếu không còn mod UE4SS nào khác. File gốc của game và gói Việt hóa hoàn toàn nguyên vẹn.",
        "pack": {
          "version": "v1.0.0",
          "url": "https://github.com/drak905/Drake-Trainer/raw/main/packages/Smurfs2-Vietnamese-v1.zip",
          "summary": "Standalone Vietnamese override pak (pakchunk99-WindowsNoEditor_P.pak, 287 KB, zero UE4SS needed): translates all 2,764 entries (2,397 unique non-empty strings) in Game.locres (en slot, Langs/EN='Tiếng Việt') and bundles Be Vietnam Pro Bold (SIL OFL 1.1, 527 glyphs, raw UE 4.27 .ufont) so every Vietnamese mark renders without boxes. Keep Options -> Ngôn Ngữ -> Mặc Định (Default). Verified live with screenshots on Title Screen, Main Menu, Save Slots, Settings/Language, Loading Card, and L_01_Forest_Master cutscene/quest UI; static Blueprint labels 'Options' and 'Return' stay English; upgrade shop/Codex/late chapters were verified by script parity check (0 errors) rather than opened screen-by-screen. Machine-assisted translation, not proofread by a human. Coexists cleanly with SM2_Trainer in any install order.",
          "summary_vi": "Gói Việt hóa độc lập dạng override pak (pakchunk99-WindowsNoEditor_P.pak, 287 KB, không cần UE4SS): dịch đủ 2.764 dòng (2.397 chuỗi duy nhất) trong Game.locres (khe en, Langs/EN='Tiếng Việt') kèm font Be Vietnam Pro Bold (SIL OFL 1.1, 527 glyph dạng .ufont chuẩn UE 4.27) hiển thị tròn trịa mọi dấu tiếng Việt không lỗi ô vuông. Hãy giữ Options -> Ngôn Ngữ ở Mặc Định. Đã chụp kiểm chứng trực tiếp trên Màn hình chờ, Menu chính, Ô lưu, Tùy chọn/Ngôn ngữ, Màn hình tải và hội thoại/nhiệm vụ trong L_01_Forest_Master; vài nhãn Blueprint cứng như 'Options' và 'Return' giữ nguyên tiếng Anh; cửa hàng nâng cấp, bách khoa và các chương sau mới kiểm bằng script (0 lỗi), chưa mở từng màn. Bản dịch có máy hỗ trợ, chưa có người đọc soát. Dùng chung ổn định với Trainer theo bất kỳ thứ tự cài đặt nào."
        }
      },
      {
        "id": "spelunky-hd",
        "title": "Spelunky HD",
        "version": "v1.0.0",
        "engine": "Native 32-bit game (Direct3D 9, GOG build gog-9)",
        "injection": "Native Proxy DLL (dinput8.dll) + MinHook + Dear ImGui D3D9",
        "thumbnail": "assets/thumbnails/spelunky.jpg",
        "downloadUrl": "https://github.com/drak905/Drake-Trainer/raw/main/packages/Spelunky-Trainer-v1.zip",
        "repoFolder": "trainers/46.Spelunky",
        "hasTranslation": true,
        "translationName": "Vietnamese v1.0.0",
        "tags": [
          "Platformer",
          "Roguelike",
          "Native 32-bit",
          "ImGui Overlay",
          "In-Game Menu",
          "Has Translation"
        ],
        "description": "Portable in-game trainer for Spelunky HD (GOG build gog-9, https://www.gog.com/game/spelunky; Spelunky.exe SHA-256 F2C2D430...BE29). It also works with the exe of the Vietnamese pack v1 (BF97A3ED...8C69); the installer refuses any other exe. It is a 32-bit dinput8.dll proxy: it loads before the game, hooks Direct3D 9 Present and Reset with MinHook and draws the menu with Dear ImGui (a system font, none shipped). Spelunky.exe and the Data folder are not edited. The installer adds only dinput8.dll and SpelunkyTrainer.ini to the game folder (the game later writes SpelunkyTrainer.log). Press F9 for the menu. Every feature has its own key (F1 to F7), all start OFF, and F11 switches the menu between Vietnamese and English. The features work for player 1 in Adventure mode. Offline, single player only: do not use it while submitting leaderboard scores. Tried live on a scratch copy and in the real folder with the Vietnamese pack: the menu, F2, F3, F4, F5, F6 (gold bars, Tutorial 1), F7 and F1 (hearts and a fall). God mode does not stop a crush, and its protection against enemies and hazards was not tested. The radar shows gold bars only. Only the Tutorial was played, not a full Adventure level. The Steam build is not supported.",
        "description_vi": "Trainer chạy ngay trong game cho Spelunky HD (bản GOG gog-9, https://www.gog.com/game/spelunky; Spelunky.exe SHA-256 F2C2D430...BE29). Cũng dùng được với exe của gói Việt hóa v1 (BF97A3ED...8C69); trình cài từ chối mọi exe khác. Đây là một proxy dinput8.dll 32-bit: nó nạp trước game, hook Direct3D 9 Present và Reset bằng MinHook và vẽ menu bằng Dear ImGui (dùng phông hệ thống, không kèm phông). Spelunky.exe và thư mục Data không bị sửa. Trình cài chỉ thêm dinput8.dll và SpelunkyTrainer.ini vào thư mục game (game sẽ tự ghi thêm SpelunkyTrainer.log). Nhấn F9 để mở menu. Mỗi tính năng có một phím riêng (F1 đến F7), tất cả mặc định TẮT, và F11 chuyển menu giữa tiếng Việt và tiếng Anh. Các tính năng áp dụng cho người chơi 1 ở chế độ Adventure. Chỉ chơi offline, một người: đừng dùng khi gửi điểm lên bảng xếp hạng. Đã thử trực tiếp trên bản sao thử và trong thư mục thật có gói Việt hóa: menu, F2, F3, F4, F5, F6 (thỏi vàng, Tutorial 1), F7 và F1 (tim và cú rơi). Bất tử không chặn chết do bị ép, và khả năng chống quái và bẫy CHƯA được thử. Rađa chỉ hiện thỏi vàng. Mới chơi Tutorial, chưa chơi một màn Adventure đầy đủ. Bản Steam không được hỗ trợ.",
        "features": [
          "In-game menu (F9)",
          "God Mode (F1): hearts locked at 20, no landing damage; crush still kills",
          "Add money (F2): +10000 per press",
          "Unlimited jump (F3)",
          "Unlimited money, bombs and ropes (F4)",
          "Run speed x2 (F5)",
          "Item radar (F6): gold bars only",
          "Refill hearts, bombs and ropes (F7)",
          "Menu language Vietnamese / English (F11)"
        ],
        "features_vi": [
          "Menu trong game (F9)",
          "Bất tử (F1): khóa tim ở 20, không mất máu khi rơi; bị ép vẫn chết",
          "Cộng tiền (F2): +10000 mỗi lần bấm",
          "Nhảy vô hạn (F3)",
          "Vàng, bom và dây vô hạn (F4)",
          "Chạy nhanh x2 (F5)",
          "Rađa vật phẩm (F6): chỉ thỏi vàng",
          "Hồi đầy tim, bom và dây (F7)",
          "Ngôn ngữ menu Việt / Anh (F11)"
        ],
        "hotkeys": [
          {
            "key": "F9",
            "effect": "Show / hide the trainer menu. Seen: the menu draws over the game (scratch copy and the real folder). Every feature starts OFF.",
            "effect_vi": "Hiện / ẩn menu trainer. Đã thấy: menu vẽ đè lên game (bản sao thử và thư mục game thật). Mọi tính năng mặc định TẮT."
          },
          {
            "key": "F1",
            "effect": "God mode (toggle): hearts locked at 20 and the landing-damage decrement removed. Seen: hearts stayed at 20 and a 6-tile fall landed without loss. Does NOT stop a crush / being embedded in rock (confirmed to kill). NOT tested: a real enemy hit (the snake test was not conclusive), spikes, pits, lava, explosions, boss and special levels. Treat them as possibly deadly.",
            "effect_vi": "Bất tử (bật / tắt): khóa tim ở 20 và bỏ phần trừ máu khi rơi. Đã thấy: tim giữ ở 20 và rơi 6 ô không mất máu. KHÔNG chặn chết do bị ép / kẹt vào đá (đã xác nhận vẫn chết). CHƯA thử: bị quái đánh thật (thử với con rắn chưa kết luận được), gai, hố, dung nham, nổ, màn trùm và màn đặc biệt. Hãy coi các trường hợp đó là có thể gây chết."
          },
          {
            "key": "F2",
            "effect": "Add money (press): +10000 gold per press (`add_money` in the ini). Seen: gold 0 to 10000.",
            "effect_vi": "Cộng tiền (bấm một lần): +10000 vàng mỗi lần (chỉnh `add_money` trong ini). Đã thấy: vàng 0 lên 10000."
          },
          {
            "key": "F3",
            "effect": "Unlimited jump (toggle): press the jump key again in the air (Z by default, `jump_key` in the ini). Seen: highest point 94.0 to 96.7 with 5 presses in the air.",
            "effect_vi": "Nhảy vô hạn (bật / tắt): bấm lại phím nhảy khi đang ở trên không (mặc định Z, chỉnh `jump_key` trong ini). Đã thấy: điểm cao nhất 94,0 lên 96,7 sau 5 lần bấm trên không."
          },
          {
            "key": "F4",
            "effect": "Unlimited money, bombs and ropes (toggle). Seen in an earlier test block.",
            "effect_vi": "Vàng, bom và dây vô hạn (bật / tắt). Đã thấy trong một đợt thử trước đó."
          },
          {
            "key": "F5",
            "effect": "Run speed x2 (toggle). Seen: step per frame 0.06 to 0.12, and it stops at the same wall.",
            "effect_vi": "Chạy nhanh x2 (bật / tắt). Đã thấy: bước mỗi khung 0,06 lên 0,12 và vẫn dừng ở cùng bức tường."
          },
          {
            "key": "F6",
            "effect": "Item radar (toggle): a box at the bottom-left, you are the centre dot. Shows gold BARS only; gold nuggets, gems, chests, crates and the exit are not shown, and a few stale objects may appear. Seen in Tutorial 1: the markers matched the 4 gold bars on the crates. NOT tested in Adventure levels. The scan costs about 50 ms every 0.75 s.",
            "effect_vi": "Rađa vật phẩm (bật / tắt): hộp ở góc dưới bên trái, chấm giữa là bạn. Chỉ hiện THỎI VÀNG; vàng cục, đá quý, rương, thùng và lối ra chưa hiện, và có thể hiện vài vật cũ đã mất. Đã thấy ở Tutorial 1: các chấm khớp 4 thỏi vàng trên các thùng. CHƯA thử ở các màn Adventure. Mỗi lần quét tốn khoảng 50 ms, 0,75 giây một lần."
          },
          {
            "key": "F7",
            "effect": "Refill hearts, bombs and ropes (press). Seen: hearts 20, bombs 99, ropes 99.",
            "effect_vi": "Hồi đầy tim, bom và dây (bấm một lần). Đã thấy: tim 20, bom 99, dây 99."
          },
          {
            "key": "F11",
            "effect": "Menu language: Vietnamese / English. Seen: the menu in Vietnamese, and the English switch in the scratch copy.",
            "effect_vi": "Ngôn ngữ menu: Tiếng Việt / Tiếng Anh. Đã thấy: menu tiếng Việt, và chuyển sang tiếng Anh trên bản sao thử."
          }
        ],
        "store": "GOG",
        "gameBuild": "GOG build gog-9 (Spelunky.exe SHA-256 F2C2D430...BE29; Direct3D 9, 32-bit). Store: https://www.gog.com/game/spelunky",
        "gameBuild_vi": "Bản GOG gog-9 (Spelunky.exe SHA-256 F2C2D430...BE29; Direct3D 9, 32-bit). Cửa hàng: https://www.gog.com/game/spelunky",
        "tested": "Tried live in the game (Windows, GOG gog-9) on a scratch copy and in the real folder with the Vietnamese pack installed. Seen: F9 menu over the game; F11 Vietnamese and English menu text; F2 gold 0 to 10000; F3 highest point 94.0 to 96.7 with 5 presses in the air; F4 unlimited money, bombs and ropes (earlier test block); F5 step per frame 0.06 to 0.12, stopping at the same wall; F7 hearts 20, bombs 99, ropes 99; F1 hearts stayed at 20 and a 6-tile fall landed without loss; F6 in Tutorial 1 the markers matched the 4 gold bars on the crates. Installer and uninstaller in a sandbox folder: install on the original, then the Vietnamese pack; the Vietnamese pack, then the trainer; running twice; uninstall back to the base; a foreign dinput8.dll saved and restored; a modified exe refused. In the real folder (Vietnamese pack installed): one install, one start with the trainer loaded (log shows the hook and the overlay ready, the menu in Vietnamese), then uninstall; the file list (path, size, time) was identical to the list taken before. NOT tested: god mode against a real enemy (the snake test was not conclusive), spikes, pits or falling out of the level, lava, explosions, boss and special levels, and any other path that sets health to 0 directly (a crush or being embedded in rock is CONFIRMED to still kill); the radar for anything but gold bars (nuggets, gems, chests, crates, exit); any full Adventure level (only Tutorial 1 was played); the Steam build and other exe builds; multiplayer, Deathmatch and the daily challenge; the release build in a live level (live tests used the debug build, same game code; the release dll was only run in the real folder to the main menu); installing the trainer first and the Vietnamese pack after it in the real folder (sandbox only).",
        "tested_vi": "Đã thử trực tiếp trong game (Windows, GOG gog-9) trên bản sao thử và trong thư mục thật có cài gói Việt hóa. Đã thấy: menu F9 hiện đè lên game; chữ menu tiếng Việt và tiếng Anh bằng F11; F2 vàng 0 lên 10000; F3 điểm cao nhất 94,0 lên 96,7 sau 5 lần bấm trên không; F4 vàng, bom và dây vô hạn (đợt thử trước); F5 bước mỗi khung 0,06 lên 0,12 và dừng ở cùng bức tường; F7 tim 20, bom 99, dây 99; F1 tim giữ ở 20 và rơi 6 ô không mất máu; F6 ở Tutorial 1 các chấm khớp 4 thỏi vàng trên các thùng. Trình cài và gỡ trong thư mục thử: cài lên bản gốc rồi cài gói Việt hóa; gói Việt hóa rồi trainer; chạy hai lần; gỡ về như ban đầu; dinput8.dll lạ được lưu và trả lại; exe đã bị sửa bị từ chối. Trong thư mục thật (đã cài gói Việt hóa): một lần cài, một lần mở game với trainer đã nạp (log cho thấy hook và lớp phủ sẵn sàng, menu tiếng Việt), rồi gỡ; danh sách tệp (đường dẫn, kích thước, thời gian) giống hệt danh sách lấy trước đó. CHƯA thử: bất tử khi bị quái đánh thật (thử với con rắn chưa kết luận được), gai, hố hoặc rơi khỏi màn, dung nham, nổ, màn trùm và màn đặc biệt, và mọi đường khác đặt máu về 0 trực tiếp (bị ép hoặc kẹt vào đá ĐÃ XÁC NHẬN vẫn chết); rađa với bất cứ thứ gì ngoài thỏi vàng (vàng cục, đá quý, rương, thùng, lối ra); một màn Adventure đầy đủ (mới chơi Tutorial 1); bản Steam và các bản exe khác; nhiều người chơi, Deathmatch và thử thách hằng ngày; bản release trong một màn chơi (các lần thử trực tiếp dùng bản debug, cùng mã game; dll release chỉ chạy trong thư mục thật tới menu chính); cài trainer trước rồi gói Việt hóa sau trong thư mục thật (chỉ thử trong thư mục thử).",
        "warnings": [
          "Only the GOG build gog-9 is supported (Spelunky.exe SHA-256 F2C2D430...BE29, or the Vietnamese pack's exe BF97A3ED...8C69). The installer refuses any other exe. The Steam build and other builds are NOT supported.",
          "God mode keeps hearts at 20 and removes landing damage. A crush or being embedded in rock still kills (confirmed). Spikes, pits, lava, explosions, boss levels and real enemy hits were NOT tested, so treat them as possibly deadly.",
          "The radar (F6) shows gold bars only, not nuggets, gems, chests, crates or the exit. It was only checked in the Tutorial, not in Adventure levels. Adventure levels were not played with the trainer.",
          "Offline, single player only, player 1 in Adventure mode. Do not use it while submitting leaderboard scores. Multiplayer, Deathmatch and the daily challenge are not supported. Use at your own risk.",
          "The installer adds dinput8.dll and SpelunkyTrainer.ini to the game folder. A different dinput8.dll already there is saved as dinput8.dll.pre-trainer.bak and restored on uninstall. The installer refuses to run while the game is open. A GOG Galaxy Verify / Repair removes the trainer files: run Install.bat again."
        ],
        "warnings_vi": [
          "Chỉ hỗ trợ bản GOG gog-9 (Spelunky.exe SHA-256 F2C2D430...BE29, hoặc exe của gói Việt hóa BF97A3ED...8C69). Trình cài từ chối mọi exe khác. Bản Steam và các bản khác KHÔNG được hỗ trợ.",
          "Bất tử giữ tim ở 20 và bỏ sát thương khi rơi. Bị ép hoặc kẹt vào đá vẫn chết (đã xác nhận). Gai, hố, dung nham, nổ, màn trùm và bị quái đánh thật CHƯA được thử, nên hãy coi là có thể gây chết.",
          "Rađa (F6) chỉ hiện thỏi vàng, không hiện vàng cục, đá quý, rương, thùng hay lối ra. Mới kiểm tra ở Tutorial, chưa ở các màn Adventure. Các màn Adventure chưa được chơi thử với trainer.",
          "Chỉ chơi offline, một người, người chơi 1 ở chế độ Adventure. Đừng dùng khi gửi điểm lên bảng xếp hạng. Không hỗ trợ nhiều người chơi, Deathmatch và thử thách hằng ngày. Tự chịu rủi ro khi dùng.",
          "Trình cài thêm dinput8.dll và SpelunkyTrainer.ini vào thư mục game. dinput8.dll khác đã có sẵn được lưu thành dinput8.dll.pre-trainer.bak và trả lại khi gỡ. Trình cài từ chối chạy khi game đang mở. GOG Galaxy Verify / Repair sẽ xóa các tệp của trainer: hãy chạy lại Install.bat."
        ],
        "install": [
          "Close the game, then download the ZIP and extract it anywhere (keep all files together).",
          "Run Install.bat. It finds the GOG folder by itself, or drag the game folder (the one with Spelunky.exe) onto Install.bat. It refuses any Spelunky.exe other than GOG gog-9 (original, or with the Vietnamese pack v1).",
          "Start the game from GOG as usual and press F9 to show or hide the trainer menu. The Vietnamese pack can be installed before or after the trainer."
        ],
        "install_vi": [
          "Đóng game, rồi tải tệp ZIP và giải nén ở bất kỳ đâu (giữ các tệp cùng nhau).",
          "Chạy Install.bat. Nó tự tìm thư mục GOG, hoặc bạn kéo thả thư mục game (thư mục có Spelunky.exe) lên Install.bat. Nó từ chối mọi Spelunky.exe khác GOG gog-9 (bản gốc, hoặc bản đã cài gói Việt hóa v1).",
          "Mở game từ GOG như bình thường rồi nhấn F9 để hiện / ẩn menu trainer. Có thể cài gói Việt hóa trước hoặc sau trainer."
        ],
        "uninstall": "Close the game and run Uninstall.bat. It removes only the trainer files (dinput8.dll, SpelunkyTrainer.ini and the log) and restores a saved dinput8.dll.pre-trainer.bak. The Vietnamese pack is left as it is.",
        "uninstall_vi": "Đóng game rồi chạy Uninstall.bat. Nó chỉ xóa các tệp của trainer (dinput8.dll, SpelunkyTrainer.ini và log) và trả lại dinput8.dll.pre-trainer.bak nếu có. Gói Việt hóa được giữ nguyên.",
        "pack": {
          "version": "v1.0.0",
          "url": "https://github.com/drak905/Drake-Trainer/raw/main/packages/Spelunky-Vietnamese-v1.zip",
          "summary": "Vietnamese text for Spelunky HD (GOG build gog-9; Spelunky.exe SHA-256 F2C2D430...BE29). Vietnamese replaces the Italian slot: in Settings > Language pick the third flag, now a red flag with a yellow star (the language names are pictures, so the flag is the only label). Or set Language: to 2 in Data\\config.txt. Italian is gone while the pack is installed; Uninstall.bat brings it back byte for byte. All 1,259 game texts are translated except the 26 shopkeeper names, which stay as they are (1,233 translated). Words drawn inside pictures (the logo, some menu art) stay English. 102 new letters were added to the game's three bitmap fonts (fontmain, fonthud, fontkid); the old letters are unchanged. The game reads text as single bytes, so the pack changes 48 bytes of Spelunky.exe: only the Italian / Vietnamese file is read as UTF-8, and French, German, Spanish and English are read as before. The original exe is kept as Spelunky.exe.VANILLA, so Uninstall.bat can restore it. The pack also changes Data\\Localization\\italian.pct, Data\\Textures\\alltex.wad (4 pictures appended at the end), alltex.wad.wix, fontmain.fnt, fonthud.fnt and fontkid.fnt, each backed up as *.VANILLA. It never touches dinput8.dll or SpelunkyTrainer.*. Seen in the game (scratch copy, 1280x720): title, main menu, help, Settings with the red flag, character select, a pickup message, journal pages and the tutorial title with all marks. One real-folder start: the Vietnamese intro story and main menu. 22 of 22 installer checks passed, also with the trainer in both orders. NOT seen: the pause menu, shops, the death screen, the later journal pages, the kid font in game, the text of the other 5 worlds, multiplayer screens and gamepad menus. The text was translated and passed the script checks, but nobody looked at it on screen. GOG build gog-9 only (the installer refuses other exes; the Steam build is not supported). A GOG Galaxy Verify / Repair removes the pack: run Install.bat again. Machine-assisted translation, not read by a native speaker.",
          "summary_vi": "Chữ tiếng Việt cho Spelunky HD (bản GOG gog-9; Spelunky.exe SHA-256 F2C2D430...BE29). Tiếng Việt thay chỗ tiếng Ý: trong Settings > Language hãy chọn lá cờ thứ ba, nay là cờ đỏ sao vàng (tên ngôn ngữ là hình ảnh nên lá cờ là nhãn duy nhất). Hoặc đặt Language: thành 2 trong Data\\config.txt. Khi cài gói thì không còn tiếng Ý; Uninstall.bat trả lại đúng từng byte. Toàn bộ 1.259 dòng chữ của game đã được dịch, trừ 26 tên chủ tiệm giữ nguyên (đã dịch 1.233 dòng). Chữ nằm trong hình ảnh (logo, một số hình menu) vẫn là tiếng Anh. Đã thêm 102 chữ cái mới vào ba phông bitmap của game (fontmain, fonthud, fontkid); các chữ cũ không đổi. Game đọc chữ theo từng byte, nên gói sửa 48 byte của Spelunky.exe: chỉ tệp Ý / Việt được đọc theo UTF-8, còn tiếng Pháp, Đức, Tây Ban Nha và Anh đọc như cũ. Exe gốc được giữ thành Spelunky.exe.VANILLA nên Uninstall.bat có thể khôi phục. Gói còn đổi Data\\Localization\\italian.pct, Data\\Textures\\alltex.wad (nối thêm 4 hình ở cuối), alltex.wad.wix, fontmain.fnt, fonthud.fnt và fontkid.fnt, mỗi tệp đều có bản sao lưu *.VANILLA. Gói không đụng tới dinput8.dll và SpelunkyTrainer.*. Đã thấy trong game (bản sao thử, 1280x720): màn hình chờ, menu chính, trợ giúp, Settings với lá cờ đỏ, chọn nhân vật, thông báo nhặt đồ, các trang nhật ký và tiêu đề hướng dẫn với đủ dấu. Một lần mở game ở thư mục thật: truyện giới thiệu và menu chính bằng tiếng Việt. 22 trên 22 kiểm tra của trình cài đạt, cả khi có trainer theo hai thứ tự. CHƯA thấy: menu tạm dừng, cửa hàng, màn chết, các trang nhật ký về sau, phông chữ trẻ em trong game, chữ của 5 thế giới còn lại, màn nhiều người chơi và menu tay cầm. Chữ đã được dịch và qua các kiểm tra bằng script, nhưng chưa ai xem trên màn hình. Chỉ bản GOG gog-9 (trình cài từ chối exe khác; bản Steam không được hỗ trợ). GOG Galaxy Verify / Repair sẽ gỡ gói này: hãy chạy lại Install.bat. Bản dịch có hỗ trợ máy, chưa có người Việt bản ngữ đọc lại."
        }
      },
      {
        "id": "duck-paradox",
        "title": "Duck Paradox",
        "version": "v1.0.0",
        "engine": "Unity 2021.1 (Mono)",
        "injection": "BepInEx 5.4.23.3 + HarmonyX Plugin (winhttp.dll)",
        "thumbnail": "assets/thumbnails/duck-paradox.jpg",
        "downloadUrl": "https://github.com/drak905/Drake-Trainer/raw/main/packages/DuckParadox-Trainer-v1.zip",
        "repoFolder": "trainers/47.Duck-Paradox",
        "hasTranslation": true,
        "translationName": "Vietnamese v1.0.0",
        "tags": [
          "Action",
          "Platformer",
          "Roguelike",
          "Unity",
          "BepInEx",
          "In-Game Menu",
          "Has Translation"
        ],
        "description": "Portable BepInEx 5 (v5.4.23.3) HarmonyX in-game trainer for Duck Paradox (GOG build 1.0.0.2, gameId 1816031813, buildId 57983711867172359, Unity 2021.1.12f1 Mono x64). Deploys via winhttp.dll + BepInEx\\plugins\\DuckParadoxTrainer.dll without editing Duck Paradox.exe, UnityPlayer.dll, or Assembly-CSharp.dll, and includes a draggable EN/VI IMGUI overlay panel (top-right y=200, clearing the stage HUD; toggle with F11 / Insert, F12 switches menu language). Supports God Mode (F1), +10,000 Survival Pts / +5 Lives / Fuel / Time Machine charge (F2), Unlimited Fuel / Lives / Pts / Shield / Special Ammo & zero cooldown (F3), Unlimited Jump & Air Dash (F4), 1.5x/2x/3x Move Speed cycle across Human & Duck forms (F5), Pickups / Ducks / Portals / Secret Walls ESP with HideTilemap fade (F6), One-Hit Kill Enemies & Bosses (F7), Full Heal / Shield / Fuel (F8), Instant Charge Time Machine (F9), and Kill All Enemies / Boss (F10). Coexists cleanly with DuckParadox-Vietnamese-v1 through shared DuckParadox_core_manifest.txt in any install/uninstall order.",
        "description_vi": "Trainer BepInEx 5 (v5.4.23.3) HarmonyX chạy ngay trong game cho Duck Paradox (bản GOG 1.0.0.2, gameId 1816031813, buildId 57983711867172359, Unity 2021.1.12f1 Mono x64). Nạp qua winhttp.dll + BepInEx\\plugins\\DuckParadoxTrainer.dll, hoàn toàn không chỉnh sửa Duck Paradox.exe, UnityPlayer.dll hay Assembly-CSharp.dll, kèm menu IMGUI song ngữ Anh/Việt kéo thả ở góc phải trên (y=200, tránh đè HUD; F11 / Insert để ẩn/hiện, F12 đổi ngôn ngữ menu). Hỗ trợ Bất tử (F1), Cộng +10.000 Điểm / +5 Mạng / Nhiên liệu & Sạc máy (F2), Nhiên liệu, Mạng, Điểm, Khiên & Đạn đặc biệt vô hạn (F3), Nhảy & Lướt trên không vô hạn (F4), Tốc độ di chuyển 2.0x/3.0x/1.5x cả dạng người & vịt (F5), ESP hiện vật phẩm, vịt, cổng & làm mờ tường ẩn (F6), Đánh 1 phát chết quái/boss (F7), Hồi đầy máu & khiên (F8), Sạc đầy Cỗ Máy Thời Gian tức thì (F9), và Diệt quái / Trùm (F10). Dùng chung lõi BepInEx với gói Việt hóa DuckParadox-Vietnamese-v1 theo bất kỳ thứ tự cài đặt nào.",
        "features": [
          "God Mode (F1): blocks Player.TakeDamage, Player.die, OxygenComponent.LoseOxygen",
          "Add Resources (F2): +10,000 Survival pts, +5 lives (cap 99), full fuel & +50 TM charge",
          "Unlimited Fuel / Lives / Pts (F3): blocks fuel loss, keeps >=9 lives, >=99,999 pts, shield & >=9 special ammo",
          "Unlimited Jump & Air Dash (F4): infinite mid-air jumps & full dash / RiftSlash charges without editing save upgrades",
          "Move Speed cycle (F5): 2.0x -> 3.0x -> 1.5x -> 1.0x OFF for both human & duck modes",
          "Show Items & Secrets ESP (F6): markers for Duck, Duckling, Pickups, Shield, KronoBit, TimeMachine, Portal & HideTilemap reveal (alpha 0.22)",
          "One-Hit Kill (F7): 999,999 damage on Enemy.TakeDamage & BossHealth.ApplyDamage",
          "Full Heal & Shield (F8): restores lives (>=3), shield, fuel & oxygen",
          "Charge Time Machine (F9): triggers TimeMachine.ChargeTimeMachine() immediately",
          "Kill All Enemies / Boss (F10): damages active non-duck enemies & bosses",
          "In-Game Panel (F11 / Insert) & EN/VI Menu Switch (F12)"
        ],
        "features_vi": [
          "Bất tử (F1): chặn Player.TakeDamage, Player.die và OxygenComponent.LoseOxygen",
          "Cộng tài nguyên (F2): +10.000 điểm Survival, +5 mạng (tối đa 99), đầy nhiên liệu & +50 sạc máy",
          "Nhiên liệu, Mạng & Điểm vô hạn (F3): chặn tụt nhiên liệu, giữ >=9 mạng, >=99.999 điểm, khiên & >=9 đạn đặc biệt",
          "Nhảy & Lướt vô hạn (F4): nhảy trên không và lướt RiftSlash không giới hạn mà không sửa nâng cấp save",
          "Tốc độ di chuyển (F5): xoay vòng 2.0x -> 3.0x -> 1.5x -> 1.0x Tắt cho cả dạng người và vịt",
          "Hiện vật phẩm & bí mật ESP (F6): đánh dấu Vịt, Vịt con, Đạn, Khiên, KronoBit, Máy thời gian, Cổng & làm mờ tường ẩn (alpha 0.22)",
          "Đánh 1 phát chết (F7): gây 999.999 sát thương qua Enemy.TakeDamage & BossHealth.ApplyDamage",
          "Hồi đầy máu & khiên (F8): khôi phục mạng (>=3), bật lại khiên, đầy nhiên liệu & oxy",
          "Sạc đầy Cỗ Máy Thời Gian (F9): kích hoạt TimeMachine.ChargeTimeMachine() ngay lập tức",
          "Diệt mọi quái & trùm (F10): sát thương toàn bộ quái thường và boss đang có trong màn",
          "Menu trong game (F11 / Insert) & Chuyển ngôn ngữ EN/VI (F12)"
        ],
        "hotkeys": [
          {
            "key": "F1",
            "effect": "God Mode (toggle): blocks incoming damage and oxygen loss. Verified live in World 1 & Survival: TakeDamage(1) kept 3->3 lives (blocked 0->1; 287->288 in Survival).",
            "effect_vi": "Bất tử (bật/tắt): chặn sát thương và mất oxy. Đã kiểm chứng trực tiếp ở World 1 & Survival: TakeDamage(1) giữ nguyên 3 mạng (số lần chặn 0->1)."
          },
          {
            "key": "F2",
            "effect": "Add +10,000 Pts / +5 Lives / Fuel / TM charge (press). Verified live: World 1 lives 3->8; Survival HUD score 99,999->109,999.",
            "effect_vi": "Cộng +10k Điểm / +5 Mạng (bấm). Đã kiểm chứng trực tiếp: World 1 tăng 3->8 mạng; màn Survival hiện ĐIỂM 109999 trên HUD."
          },
          {
            "key": "F3",
            "effect": "Unlimited Fuel / Lives / Pts / Special Ammo (toggle). Verified live: ConsumeFuel(50) kept fuel 100/100.",
            "effect_vi": "Nhiên liệu, Mạng & Điểm vô hạn (bật/tắt). Đã kiểm chứng: ConsumeFuel(50) vẫn giữ nguyên 100/100 nhiên liệu."
          },
          {
            "key": "F4",
            "effect": "Unlimited Jump & Air Dash (toggle). Verified live: extraJumps=99, mid-air resets 0->2 without saving cheat upgrades.",
            "effect_vi": "Nhảy & Lướt vô hạn (bật/tắt). Đã kiểm chứng: extraJumps=99, giữ lơ lửng không cạn lượt nhảy (reset 0->2) và không ghi bẩn file save."
          },
          {
            "key": "F5",
            "effect": "Move Speed Multiplier (cycle 2.0x -> 3.0x -> 1.5x -> OFF). Verified live: 330.0 -> 660.0 -> 990.0 -> 495.0 -> 330.0.",
            "effect_vi": "Tăng Tốc Độ (xoay vòng 2.0x -> 3.0x -> 1.5x -> Tắt). Đã kiểm chứng trực tiếp: 330.0 -> 660.0 -> 990.0 -> 495.0 -> 330.0."
          },
          {
            "key": "F6",
            "effect": "Show Items & Secrets ESP (toggle). Verified live in World 1 stages (esp=8 & esp=6): shields, TimeMachine, pickups, secret blocks & HideTilemap alpha fade.",
            "effect_vi": "Hiện Vật Phẩm & Bí Mật ESP (bật/tắt). Đã kiểm chứng trực tiếp ở World 1 (esp=8 & esp=6): đánh dấu Khiên, Cỗ máy thời gian, vật phẩm & làm mờ tường ẩn."
          },
          {
            "key": "F7",
            "effect": "One-Hit Kill Enemies/Boss (toggle): Verified live on BossHealth in Level_world2_BOSS (bOhk=True, ohkCount=1); regular Enemy hook verified by C# signature/prefix check only (0 active enemies in tested spawns).",
            "effect_vi": "Đánh 1 Phát Chết Quái/Trùm (bật/tắt): Đã kiểm chứng trực tiếp trên BossHealth tại Level_world2_BOSS (bOhk=True, ohkCount=1); hook trên quái Enemy thường mới kiểm qua mã C# (vị trí kiểm thử có 0 quái thường)."
          },
          {
            "key": "F8",
            "effect": "Full Heal, Shield & Fuel (press). Verified live restoring broken shield (True->False->True) and refilling fuel.",
            "effect_vi": "Hồi Đầy Máu, Khiên & Nhiên Liệu (bấm). Đã kiểm chứng bật lại khiên đã vỡ (True->False->True) và nạp đầy nhiên liệu."
          },
          {
            "key": "F9",
            "effect": "Charge Time Machine (press). Verified live: tmCharged=True (updates Time Machine indicator to 'Sẵn sàng!' in Vietnamese mode).",
            "effect_vi": "Sạc Đầy Cỗ Máy Thời Gian (bấm). Đã kiểm chứng trực tiếp: tmCharged=True (hiện chữ 'Sẵn sàng!' trong gói Việt hóa)."
          },
          {
            "key": "F10",
            "effect": "Kill All Enemies / Boss (press): damages active non-duck enemies and bosses. Tested returning 0 when no regular enemies stood spawned; BossHealth OHK tested via F7.",
            "effect_vi": "Diệt Mọi Quái & Trùm (bấm): tiêu diệt quái thường không phải vịt và trừ máu boss. Mới thử khi màn chỉ có boss (F7 đã kiểm tra BossHealth; quái thường chưa gặp đợt spawn)."
          },
          {
            "key": "F11 / Insert",
            "effect": "Hide / Show the top-right draggable trainer overlay panel.",
            "effect_vi": "Ẩn / Hiện menu trainer kéo thả ở góc phải trên."
          },
          {
            "key": "F12",
            "effect": "Toggle trainer menu language between English and Tiếng Việt (saved in drake.duckparadox.trainer.cfg).",
            "effect_vi": "Chuyển đổi ngôn ngữ menu trainer giữa Tiếng Anh và Tiếng Việt."
          }
        ],
        "store": "GOG",
        "gameBuild": "GOG 1.0.0.2 (gameId 1816031813, buildId 57983711867172359, Unity 2021.1.12f1 Mono x64), Duck Paradox.exe SHA-256 6521B27D...006E71, Assembly-CSharp.dll SHA-256 43644411...74CC7, BepInEx 5.4.23.3",
        "gameBuild_vi": "Bản GOG 1.0.0.2 (gameId 1816031813, buildId 57983711867172359, Unity 2021.1.12f1 Mono x64), Duck Paradox.exe SHA-256 6521B27D...006E71, Assembly-CSharp.dll SHA-256 43644411...74CC7, BepInEx 5.4.23.3",
        "tested": "Verified live in GOG 1.0.0.2 windowed (1280x720) alongside DuckParadox-Vietnamese-v1 across Main Menu, Options, HUB Level, Level_world1_phase1_1, phase2_1, Level_X Survival Mode, and Level_world2_BOSS (PrintWindow captures + telemetry): F1 God Mode (3->3 lives, blocked 0->1 & Survival 287->288), F2 (+5 lives, Survival HUD 99,999->109,999), F3 ConsumeFuel(50) blocked (100->100), F4 (99 extraJumps, 0->2 air resets), F5 speed cycle (330->660->990->495->330), F6 ESP (esp=8 & 6 markers + HideTilemap reveal), F7 One-Hit Kill on BossHealth in Level_world2_BOSS (bOhk=True, ohkCount=1), F8 shield restore (True->False->True), F9 Time Machine charge (tmCharged=True), F11 hide/show, F12 EN/VI menu switch. Hotkey actions were triggered via the opt-in DP_SELFTEST_CMD bridge because the test host desktop is locked against Win32 SendInput. Untested live: F7 & F10 against active non-boss Enemy wave spawns (tested timings had enemies=0; checked by C# hook inspection), Steam/Epic builds (refused by hash check). Coexistence install/uninstall verified in both orders with 0 leftover files and exact vanilla hashes.",
        "tested_vi": "Đã kiểm chứng chạy thật trên bản GOG 1.0.0.2 chế độ cửa sổ (1280x720) cùng gói Việt hóa qua Main Menu, Options, HUB Level, Level_world1_phase1_1, phase2_1, Level_X Survival Mode và Level_world2_BOSS (ảnh chụp PrintWindow + log): F1 Bất tử (3->3 mạng, chặn 0->1 & Survival 287->288), F2 (+5 mạng, Survival HUD 99.999->109.999), F3 chặn ConsumeFuel(50) giữ 100/100, F4 (99 lần nhảy, reset 0->2), F5 xoay tốc độ (330->660->990->495->330), F6 ESP (esp=8 & 6 mốc + làm mờ tường ẩn), F7 Đánh 1 phát chết BossHealth tại Level_world2_BOSS (bOhk=True, ohkCount=1), F8 bật lại khiên (True->False->True), F9 sạc đầy Cỗ Máy Thời Gian, F11 ẩn/hiện menu, F12 đổi menu EN/VI. Do máy kiểm thử bị khóa desktop nên thao tác phím được gửi qua biến môi trường thử nghiệm DP_SELFTEST_CMD. Chưa kiểm chứng thực tế: F7 & F10 trên đợt quái Enemy thường đang sống (thời điểm đo có enemies=0, đã kiểm qua mã hook), bản Steam/Epic (bị từ chối bởi kiểm tra mã băm). Đã kiểm thử cài/gỡ chung với gói Việt hóa theo cả hai thứ tự (0 file thừa, giữ nguyên mã băm gốc).",
        "warnings": [
          "Offline single-player only (LeaderboardsService is an offline stub in this GOG build). Steam/Epic builds with differing hashes are rejected.",
          "Back up %USERPROFILE%\\AppData\\LocalLow\\Magic Games\\Duck Paradox and HKCU\\Software\\Magic Games\\Duck Paradox before testing if you want clean saves.",
          "Winhttp.dll / BepInEx 5 loader files may trigger false positives on strict heuristic antivirus scanners."
        ],
        "warnings_vi": [
          "Chỉ dùng chơi đơn offline (LeaderboardsService trong bản GOG này là stub ngoại tuyến). Các bản Steam/Epic khác mã băm sẽ bị từ chối.",
          "Hãy sao lưu %USERPROFILE%\\AppData\\LocalLow\\Magic Games\\Duck Paradox và nhánh registry HKCU\\Software\\Magic Games\\Duck Paradox nếu muốn giữ save sạch.",
          "Một số phần mềm diệt virus có thể báo nhầm file nạp winhttp.dll / BepInEx 5."
        ],
        "install": [
          "Close Duck Paradox, download and extract DuckParadox-Trainer-v1.zip anywhere on your PC.",
          "Double-click Install.bat (auto-detects GOG Registry 1816031813 and common game folders, or drag your game folder onto Install.bat).",
          "Launch Duck Paradox.exe or start via GOG Galaxy. Press F11 / Insert to toggle the menu and F12 for EN/VI."
        ],
        "install_vi": [
          "Đóng game Duck Paradox, tải và giải nén DuckParadox-Trainer-v1.zip vào bất kỳ thư mục nào.",
          "Bấm đúp Install.bat (tự tìm bản GOG qua Registry 1816031813 và ổ đĩa, hoặc kéo thả thư mục game vào cửa sổ).",
          "Mở Duck Paradox.exe hoặc qua GOG Galaxy. Bấm F11 / Insert để ẩn/hiện menu và F12 đổi EN/VI."
        ],
        "uninstall": "Close the game and run Uninstall.bat. Removes DuckParadoxTrainer.dll and drake.duckparadox.trainer.cfg cleanly, and removes the shared BepInEx core only if no other BepInEx plugin remains.",
        "uninstall_vi": "Tắt game rồi chạy Uninstall.bat. Xóa sạch DuckParadoxTrainer.dll và drake.duckparadox.trainer.cfg, và chỉ gỡ lõi BepInEx dùng chung khi không còn plugin nào khác (giữ nguyên file gốc và gói Việt hóa nếu vẫn cài).",
        "pack": {
          "version": "v1.0.0",
          "url": "https://github.com/drak905/Drake-Trainer/raw/main/packages/DuckParadox-Vietnamese-v1.zip",
          "summary": "BepInEx 5 Vietnamese language pack (DuckParadoxVietnamese.dll + DuckParadoxVI\\vi.tsv + BeVietnamPro-Bold.ttf, SIL OFL 1.1, zero original game files modified). Translates all 315 LanguageDictionary keys from sharedassets0.assets, adds TIẾNG VIỆT as the 11th language (slot 10) in Options -> Language, auto-selects it on first launch, and builds a 527-glyph runtime TMP SDF fallback font covering all Vietnamese marks cleanly. Verified live on Main Menu, Options (zero overlap after shortening STG_SFX), Hub, World 1 stages & upgrade cards, Survival HUD, and Boss arena. Title logo artwork and intentional proper nouns/puns stay original; Uninstall.bat resets PlayerPrefs Lang >= 10 back to English (0). Machine-assisted translation; coexists with DuckParadox-Trainer-v1 in any order.",
          "summary_vi": "Gói Việt hóa dùng plugin BepInEx 5 (DuckParadoxVietnamese.dll + DuckParadoxVI\\vi.tsv + BeVietnamPro-Bold.ttf, SIL OFL 1.1, không sửa file gốc nào của game). Dịch toàn bộ 315 khóa trong LanguageDictionary (sharedassets0.assets), thêm TIẾNG VIỆT làm ngôn ngữ thứ 11 (chỉ mục 10) trong TÙY CHỌN -> NGÔN NGỮ, tự động chọn trong lần đầu mở game và tạo font TextMeshPro SDF 527 glyph khi chạy để hiển thị sắc nét mọi dấu tiếng Việt. Đã kiểm chứng trực tiếp trên Menu chính, Tùy chọn, Hub, màn World 1 & thẻ nâng cấp, chế độ Survival và màn Boss. Logo ảnh gốc và một số tên riêng/chơi chữ được giữ nguyên; Uninstall.bat tự đặt lại PlayerPrefs Lang >= 10 về Tiếng Anh (0). Bản dịch có máy hỗ trợ; dùng chung với Trainer theo mọi thứ tự."
        }
      },
      {
        "id": "framed-collection",
        "title": "FRAMED Collection",
        "version": "v1.0.0",
        "engine": "Custom C++ (32-bit x86, SDL2 + OpenGL 3.0)",
        "injection": "Native Proxy DLL (version.dll) + MinHook + Dear ImGui",
        "thumbnail": "assets/thumbnails/framed-collection.jpg",
        "downloadUrl": "https://github.com/drak905/Drake-Trainer/raw/main/packages/FramedCollection-Trainer-v1.zip",
        "repoFolder": "trainers/48.FRAMED-Collection",
        "hasTranslation": true,
        "translationName": "Vietnamese v1.0.0",
        "tags": [
          "Puzzle",
          "Atmospheric",
          "Native C++",
          "Native 32-bit",
          "ImGui Overlay",
          "In-Game Menu",
          "Has Translation"
        ],
        "description": "Portable 32-bit x86 native proxy trainer (bin\\version.dll forwarding all 17 Windows VERSION.dll exports cleanly) for FRAMED Collection (GOG buildId 59864470185306663, gameId 1974250642; SDL2 + OpenGL 3.0). Leaves Framed.exe, SDL2.dll, glew32.dll, OpenAL32.dll, and all asset archives untouched while hooking SDL2 / WGL OpenGL 3.0 (#version 130) + MinHook game hooks to render a bilingual EN/VI Dear ImGui control panel (F11 hide/show, F12 EN/VI). Features God Mode / Never Fail (F1), Unlock All FRAMED 1 & FRAMED 2 Chapters (F2), Unlock All Locked Panels (F3), Free Edit During Playback & Immovable Override (F4), Playback Speed Multiplier 0.5x–4.0x (F5), Live Comic Panel Bounding ESP + Status Pill (F6), Instant Win Scene (F7), Prev/Next Chapter Jump (F8/F9), and Native Fast-Forward (F10). Pairs seamlessly with FramedCollection-Vietnamese-v1 (zero shared files).",
        "description_vi": "Trainer proxy gốc 32-bit x86 (bin\\version.dll chuyển tiếp đầy đủ 17 export VERSION.dll của Windows) cho FRAMED Collection (bản GOG buildId 59864470185306663, gameId 1974250642; engine C++ SDL2 + OpenGL 3.0). Hoàn toàn không chỉnh sửa Framed.exe, SDL2.dll, glew32.dll, OpenAL32.dll hay file tài nguyên nào, tích hợp MinHook + Dear ImGui OpenGL 3.0 (#version 130) với bảng điều khiển song ngữ Anh/Việt (F11 ẩn/hiện, F12 đổi EN/VI). Hỗ trợ Bất tử / Không thất bại (F1), Mở khóa toàn bộ màn FRAMED 1 & FRAMED 2 (F2), Mở khóa mọi ô truyện bị khóa (F3), Chỉnh sửa tự do khi đang chạy (F4), Chỉnh tốc độ phát 0.5x–4.0x (F5), Khung ESP đánh dấu vị trí & trạng thái từng ô truyện (F6), Thắng màn tức thì (F7), Nhảy màn trước/sau (F8/F9), và Tua nhanh gốc (F10). Hoạt động song song độc lập với gói Việt hóa FramedCollection-Vietnamese-v1.",
        "features": [
          "God Mode / Never Fail (F1): blocks runner failure states cleanly (A/B live verified in Scene 3)",
          "Unlock All Chapters (F2): unlocks all FRAMED 1 (22 chapters) & FRAMED 2 stages (highestUnlocked=9008)",
          "Unlock All Panels (F3): overrides locked panel constraints for full rearrangement",
          "Free Edit Anytime (F4): allows dragging and swapping panels even while scenes are playing",
          "Playback Speed Multiplier (F5): cycles 1.0x -> 2.0x -> 3.0x -> 4.0x -> 0.5x -> 1.0x via delta-time hooks",
          "Comic Panel ESP & HUD Pill (F6): draws exact bounding boxes (#1..#N [LOCK]) + non-overlapping bottom-left badge",
          "Instant Win Scene (F7), Prev Scene (F8), Next Scene (F9) with safe launcher guard",
          "Native Fast-Forward (F10): toggles engine fastForward mode",
          "Draggable EN/VI Dear ImGui Menu (F11 Hide/Show, F12 Language Switch, clean Segoe UI Vietnamese font)"
        ],
        "features_vi": [
          "Bất tử / Không thất bại (F1): chặn trạng thái thua màn (đã kiểm chứng đối chứng A/B tại Scene 3)",
          "Mở khóa tất cả màn (F2): mở khóa toàn bộ chương FRAMED 1 (22 màn) & FRAMED 2 (highestUnlocked=9008)",
          "Mở khóa mọi ô truyện (F3): bỏ qua trạng thái khóa ô để sắp xếp lại tự do",
          "Chỉnh sửa tự do mọi lúc (F4): cho phép kéo và đổi chỗ các khung truyện ngay cả khi nhân vật đang chạy",
          "Tốc độ phát (F5): xoay vòng 1.0x -> 2.0x -> 3.0x -> 4.0x -> 0.5x -> 1.0x qua hook thời gian",
          "Khung ESP ô truyện & thanh trạng thái (F6): vẽ viền đánh số từng khung (#1..#N [KHÓA]) ở góc dưới trái không che UI",
          "Thắng màn tức thì (F7), Về màn trước (F8), Qua màn sau (F9) có kiểm tra an toàn tại Launcher",
          "Tua nhanh gốc (F10): bật/tắt cờ fastForward của engine",
          "Menu Dear ImGui kéo thả Anh/Việt (F11 ẩn/hiện, F12 đổi ngôn ngữ, hiển thị Segoe UI Tiếng Việt sắc nét)"
        ],
        "hotkeys": [
          {
            "key": "F1",
            "effect": "God Mode / Never Fail (toggle): prevents failing when a character is caught. A/B live verified in FRAMED 1 Scene 3 (ID 3): OFF failed at playIdx=1; ON stayed didFail=False and completed Scene 3 into Scene 4.",
            "effect_vi": "Bất tử / Không thất bại (bật/tắt): chặn thua màn khi bị cảnh sát phát hiện. Đã kiểm chứng A/B tại Scene 3: tắt F1 thua ở playIdx=1; bật F1 chạy xuyên suốt 0->6 sang Scene 4."
          },
          {
            "key": "F2",
            "effect": "Unlock All Chapters (press): sets highestUnlocked=9008 and gameCompleted=True across FRAMED 1 & 2. Visually verified in Chapter Select (all 22 FRAMED 1 chapters unlocked).",
            "effect_vi": "Mở khóa toàn bộ chương (bấm): đặt highestUnlocked=9008 và gameCompleted=True cho cả FRAMED 1 & 2 (đã xác nhận ảnh chụp màn Chọn màn)."
          },
          {
            "key": "F3",
            "effect": "Unlock All Panels (toggle): overrides GetLockedPanels and IsPanelSpecialLocked so locked comic panels remain editable (rl=0 verified live in FRAMED 2 Scene 1).",
            "effect_vi": "Mở khóa mọi ô truyện (bật/tắt): bỏ qua GetLockedPanels và IsPanelSpecialLocked để kéo thả các ô bị khóa (xác nhận rl=0 tại FRAMED 2 Scene 1)."
          },
          {
            "key": "F4",
            "effect": "Free Edit Anytime (toggle): overrides GetUnmovablePanels and IsPanelImmovable for live editing during playback (ia=1 verified live in FRAMED 2 Scene 1).",
            "effect_vi": "Chỉnh sửa tự do mọi lúc (bật/tắt): bỏ qua GetUnmovablePanels và IsPanelImmovable khi đang phát (xác nhận ia=1 tại FRAMED 2 Scene 1)."
          },
          {
            "key": "F5",
            "effect": "Speed Multiplier (cycle 1.0x -> 2.0x -> 3.0x -> 4.0x -> 0.5x -> 1.0x). Verified live cycling through 3.0x, 4.0x, 0.5x, 1.0x, 2.0x.",
            "effect_vi": "Tốc độ phát (xoay vòng 1.0x -> 2.0x -> 3.0x -> 4.0x -> 0.5x -> 1.0x). Đã kiểm chứng trực tiếp đủ 5 nấc tốc độ."
          },
          {
            "key": "F6",
            "effect": "Comic Panel ESP & HUD Pill (toggle): highlights panel frames (#1..#N [LOCK]) and draws a clean bottom-left status badge. Verified visually in FRAMED 1 (6 panels) and FRAMED 2 (3 panels).",
            "effect_vi": "ESP khung truyện & thẻ trạng thái (bật/tắt): viền đánh số ô (#1..#N [KHÓA]) kèm thẻ góc dưới trái (kiểm chứng ảnh trên FRAMED 1 và FRAMED 2)."
          },
          {
            "key": "F7",
            "effect": "Instant Win Scene (press): triggers immediate chapter victory and transitions forward (verified live sceneId 3 -> 4).",
            "effect_vi": "Thắng màn tức thì (bấm): hoàn thành ngay màn hiện tại và chuyển sang màn kế tiếp (kiểm chứng sceneId 3 -> 4)."
          },
          {
            "key": "F8",
            "effect": "Previous Scene (press): jumps back one chapter cleanly (verified live sceneId 4 -> 3).",
            "effect_vi": "Quay lại màn trước (bấm): lùi lại 1 chương (kiểm chứng sceneId 4 -> 3)."
          },
          {
            "key": "F9",
            "effect": "Next Scene / Skip (press): jumps ahead one chapter (verified live sceneId 3 -> 4; launcher gm+0x57C null-guarded).",
            "effect_vi": "Chuyển màn sau / Bỏ qua (bấm): nhảy tới chương kế tiếp (kiểm chứng sceneId 3 -> 4; có kiểm tra an toàn tại Launcher)."
          },
          {
            "key": "F10",
            "effect": "Native Fast-Forward (toggle): switches the game's internal fastForward flag (verified fastForward=True).",
            "effect_vi": "Tua nhanh gốc của game (bật/tắt): bật cờ fastForward nội bộ của engine."
          },
          {
            "key": "F11",
            "effect": "Hide / Show the draggable Dear ImGui trainer overlay.",
            "effect_vi": "Ẩn / Hiện bảng điều khiển trainer Dear ImGui có thể kéo thả."
          },
          {
            "key": "F12",
            "effect": "Toggle trainer menu language between English and Tiếng Việt.",
            "effect_vi": "Chuyển đổi ngôn ngữ menu trainer giữa Tiếng Anh và Tiếng Việt."
          }
        ],
        "store": "GOG",
        "gameBuild": "GOG buildId 59864470185306663 (gameId 1974250642, 32-bit x86 MSVC 2013, SDL2 + OpenGL 3.0), bin\\Framed.exe SHA-256 DC2E4826...8092, bin\\SDL2.dll FA3C8E8E...ECB",
        "gameBuild_vi": "Bản GOG buildId 59864470185306663 (gameId 1974250642, 32-bit x86 MSVC 2013, SDL2 + OpenGL 3.0), bin\\Framed.exe SHA-256 DC2E4826...8092, bin\\SDL2.dll FA3C8E8E...ECB",
        "tested": "Verified live in GOG FRAMED Collection (E:\\GOGGalaxy\\FRAMED Collection, 1920x1080 glReadPixels captures + FRAMED_SELFTEST_CMD/LOG telemetry) alongside FramedCollection-Vietnamese-v1: clean normal launch produces 0 FramedTrainer.log files; ASLR proxy load verified (bin\\version.dll 17/17 VERSION exports); A/B live F1 God Mode proof in FRAMED 1 Scene 3 (OFF failed at playIdx=1 -> StopPlay; ON completed playIdx 0->6 -> Scene 4); F2 unlocked all 22 FRAMED 1 chapters (highestUnlocked=9008); F3/F4 (rl=0, ia=1 in FRAMED 2 Scene 1 ID 2001); F5 speed cycle (3.0/4.0/0.5/1.0/2.0x); F6 ESP verified visually on FRAMED 1 (6 panels) & FRAMED 2 (3 panels); F7/F8/F9 (3->4->3->4) + Launcher null-guard; F10 fastForward=True; F11/F12 UI toggle. Untested / Limits: non-GOG builds rejected by SHA-256 check; physical SendInput not used (locked test host); automated click on Settings stayed on Settings so controls_pc.png (2880x1620) was inspected offline in controls_preview.png and deployed into assets\\mod\\ui\\settings\\controls_pc.png rather than live-captured on the Controls sub-screen; only opening chapters played rather than full FRAMED 1 & 2 playthroughs. Both portable ZIPs passed Order A/B sandbox coexistence checks (44 files SHA256SUMS each), wrong-EXE rejection, standalone ziglang rebuild, and real-folder auto-detect install with all 4 vanilla binary hashes intact.",
        "tested_vi": "Đã kiểm chứng chạy thật trên bản GOG FRAMED Collection (1920x1080 chụp qua glReadPixels + log FRAMED_SELFTEST_CMD) cùng gói Việt hóa: khởi động bình thường không sinh file log thừa; proxy bin\\version.dll nạp sạch đủ 17 export; đối chứng A/B Bất tử F1 tại FRAMED 1 Scene 3 (tắt F1 thua ở playIdx=1; bật F1 hoàn tất 0->6 sang Scene 4); F2 mở khóa đủ 22 màn FRAMED 1; F3/F4 xác nhận rl=0, ia=1 tại FRAMED 2 Scene 1; F5 xoay tốc độ 3.0/4.0/0.5/1.0/2.0x; F6 ESP hiển thị chính xác 6 khung FRAMED 1 & 3 khung FRAMED 2; F7/F8/F9 (3->4->3->4); F10 tua nhanh; F11/F12. Chưa thử / giới hạn: bản ngoài GOG bị từ chối bởi kiểm tra mã băm; thao tác tự động gửi qua FRAMED_SELFTEST_CMD do máy test khóa desktop; lần bấm tự động vào Cài đặt chưa chuyển sang màn Điều khiển nên controls_pc.png (2880x1620) được kiểm tra ảnh nguồn ở controls_preview.png và triển khai sẵn trong assets\\mod\\ui\\settings\\controls_pc.png; chỉ chơi các màn đầu thay vì trọn bộ FRAMED 1 & 2. Cả hai file ZIP di động đều vượt qua kiểm tra cài/gỡ Order A & Order B trên sandbox, từ chối EXE sai, biên dịch lại mã nguồn độc lập và giữ nguyên 4 mã băm file gốc.",
        "warnings": [
          "Offline single-player GOG build only (buildId 59864470185306663). Other versions/stores failing the SHA-256 check are refused by Install.bat.",
          "Using F2 (Unlock All) or F7/F9 updates local progress in %USERPROFILE%\\Saved Games\\FRAMED Collection — back up that folder first if you want clean saves.",
          "Proxy DLLs (bin\\version.dll) may trigger false positives on strict heuristic antivirus scanners; full rebuildable C++ source is included."
        ],
        "warnings_vi": [
          "Chỉ hỗ trợ bản GOG offline (buildId 59864470185306663). Các bản/nền tảng khác mã băm sẽ bị Install.bat từ chối để tránh lỗi.",
          "Dùng F2 (Mở khóa màn) hoặc F7/F9 sẽ lưu tiến trình vào %USERPROFILE%\\Saved Games\\FRAMED Collection — hãy sao lưu thư mục này trước nếu cần giữ save sạch.",
          "DLL proxy (bin\\version.dll) có thể bị phần mềm diệt virus báo nhầm; mã nguồn C++ đầy đủ đi kèm để bạn tự biên dịch kiểm chứng."
        ],
        "install": [
          "Close FRAMED Collection, download and extract FramedCollection-Trainer-v1.zip anywhere on your PC.",
          "Double-click Install.bat (auto-detects GOG Registry 1974250642 and common drive paths, or drag the game folder onto Install.bat).",
          "Launch Framed.exe or start via GOG Galaxy. Press F11 to toggle the ImGui panel and F12 to switch EN/VI."
        ],
        "install_vi": [
          "Đóng game FRAMED Collection, tải và giải nén FramedCollection-Trainer-v1.zip vào bất kỳ thư mục nào.",
          "Bấm đúp Install.bat (tự tìm bản GOG qua Registry 1974250642 và ổ đĩa, hoặc kéo thả thư mục game vào Install.bat).",
          "Mở Framed.exe hoặc chạy qua GOG Galaxy. Nhấn F11 để ẩn/hiện bảng menu và F12 để đổi Anh/Việt."
        ],
        "uninstall": "Close FRAMED Collection and run Uninstall.bat. Removes bin\\version.dll, FramedTrainer.ini, FramedTrainer.log, and FramedTrainer_install_manifest.txt cleanly while preserving vanilla binaries and any installed Vietnamese pack.",
        "uninstall_vi": "Đóng game rồi chạy Uninstall.bat. Xóa sạch bin\\version.dll, FramedTrainer.ini, FramedTrainer.log và FramedTrainer_install_manifest.txt, giữ nguyên toàn bộ file gốc và gói Việt hóa nếu có.",
        "pack": {
          "version": "v1.0.0",
          "url": "https://github.com/drak905/Drake-Trainer/raw/main/packages/FramedCollection-Vietnamese-v1.zip",
          "summary": "Native assets\\mod\\ Vietnamese localization pack (36 PNG textures + BeVietnamPro-Bold OFL font license, zero executable or vanilla archive modifications). Uses the engine's built-in Win32File::ResolveFilePath priority lookup (../assets/mod/ before ../assets/<lang>/) to localize the Collection Launcher, Settings menu, Quit confirmation dialogs, Chapter Select headers, and PC Controls diagram cleanly. Live 1920x1080 screenshots verified the Collection Launcher, Settings screen, FRAMED 1 Chapter Select, and FRAMED 1 & 2 gameplay alongside the trainer; settings\\controls_pc.png (2880x1620) was verified via compiled controls_preview.png and staged under payload\\assets\\mod\\ui\\settings\\controls_pc.png (automated click stayed on Settings instead of entering the Controls sub-screen). Fully reversible in any order alongside FramedCollection-Trainer-v1.",
          "summary_vi": "Gói Việt hóa dùng cơ chế nạp mod gốc assets\\mod\\ của engine (36 ảnh PNG giao diện + giấy phép font Be Vietnam Pro OFL, hoàn toàn không sửa EXE hay gói tài nguyên gốc). Tận dụng hàm Win32File::ResolveFilePath sẵn có của game (ưu tiên ../assets/mod/ trước ../assets/<lang>/) để Việt hóa Màn hình chính Bộ sưu tập, Cài đặt, Hộp thoại xác nhận thoát, Chọn màn và Sơ đồ điều khiển PC. Đã kiểm chứng ảnh chụp 1920x1080 trực tiếp cùng Trainer trên Màn hình chính, Cài đặt, Chọn màn FRAMED 1 và màn chơi FRAMED 1 & 2; ảnh sơ đồ điều khiển settings\\controls_pc.png (2880x1620) đã kiểm tra qua bản dựng controls_preview.png và đặt sẵn trong assets\\mod\\ui\\settings\\controls_pc.png (nút tự động vào Điều khiển chưa chuyển màn khi test). Gỡ sạch và dùng chung hoàn toàn độc lập với Trainer theo mọi thứ tự."
        }
      },
      {
        "id": "snake-core",
        "title": "Snake Core",
        "version": "v1.0.0",
        "engine": "Java 17 / libGDX 1.14",
        "injection": "Java bytecode overlay (GOG classpath)",
        "thumbnail": "assets/thumbnails/snake-core.jpg",
        "downloadUrl": "https://github.com/drak905/Drake-Trainer/raw/main/packages/SnakeCore-Trainer-Vietnamese-v1.zip",
        "repoFolder": "trainers/49.Snake-Core",
        "hasTranslation": true,
        "translationName": "Vietnamese v1.0.0 (included)",
        "tags": [
          "Arcade",
          "Java",
          "In-Game Menu",
          "Has Translation"
        ],
        "description": "A bilingual trainer and Vietnamese UI patch for Snake Core on Windows. The installer builds the Java overlay from the local GOG JAR and backs up the launcher configuration for uninstallation.",
        "description_vi": "Trainer song ngữ và bản Việt hóa giao diện Snake Core trên Windows. Trình cài đặt tạo JAR bổ sung từ bản GOG trên máy và sao lưu cấu hình khởi chạy để có thể gỡ bản vá.",
        "features": [
          "God mode (F1)",
          "Add 500 Plasma (F2)",
          "Unlimited Plasma (F3)",
          "Persistent pickups and shield (F4)",
          "Squad speed x2 (F5)",
          "Pickup map (F6)",
          "Heal squad (F7)",
          "Show or hide the menu (F11)",
          "Switch between English and Vietnamese (F12)"
        ],
        "features_vi": [
          "Bất tử (F1)",
          "Thêm 500 Plasma (F2)",
          "Plasma vô hạn (F3)",
          "Duy trì vật phẩm và khiên (F4)",
          "Tốc độ đội hình gấp đôi (F5)",
          "Bản đồ vật phẩm (F6)",
          "Hồi máu cả đội (F7)",
          "Ẩn hoặc hiện menu (F11)",
          "Chuyển Anh / Việt (F12)"
        ],
        "hotkeys": [
          {
            "key": "F1",
            "effect": "God mode",
            "effect_vi": "Bất tử"
          },
          {
            "key": "F2",
            "effect": "Add 500 Plasma",
            "effect_vi": "Thêm 500 Plasma"
          },
          {
            "key": "F3",
            "effect": "Unlimited Plasma",
            "effect_vi": "Plasma vô hạn"
          },
          {
            "key": "F4",
            "effect": "Persistent pickups and shield",
            "effect_vi": "Duy trì vật phẩm và khiên"
          },
          {
            "key": "F5",
            "effect": "Squad speed x2",
            "effect_vi": "Tốc độ đội hình gấp đôi"
          },
          {
            "key": "F6",
            "effect": "Pickup map",
            "effect_vi": "Bản đồ vật phẩm"
          },
          {
            "key": "F7",
            "effect": "Heal squad",
            "effect_vi": "Hồi máu cả đội"
          },
          {
            "key": "F11",
            "effect": "Show or hide the menu",
            "effect_vi": "Ẩn hoặc hiện menu"
          },
          {
            "key": "F12",
            "effect": "Switch between English and Vietnamese",
            "effect_vi": "Chuyển Anh / Việt"
          }
        ],
        "store": "GOG",
        "gameBuild": "Snake Core 1.6.1, GOG build 59858667114583676",
        "gameBuild_vi": "Snake Core 1.6.1, bản GOG 59858667114583676",
        "warnings": [
          "Snake Core has no player-controlled jump. Some hardcoded mission, tutorial, and settings text remains in English."
        ],
        "warnings_vi": [
          "Snake Core không có nút nhảy. Một số nội dung nhiệm vụ, hướng dẫn và cài đặt vẫn hiển thị tiếng Anh."
        ],
        "install": [
          "Close Snake Core and extract the portable ZIP.",
          "Run Install.bat and select the GOG game folder if requested.",
          "Launch Snake Core.exe. F11 toggles the menu and F12 switches language."
        ],
        "install_vi": [
          "Thoát Snake Core và giải nén gói ZIP.",
          "Chạy Install.bat và chọn thư mục cài game GOG nếu được hỏi.",
          "Mở Snake Core.exe. Nhấn F11 để ẩn hoặc hiện menu và F12 để đổi ngôn ngữ."
        ],
        "uninstall": "Close the game and run Uninstall.bat to restore its original launcher configuration.",
        "uninstall_vi": "Thoát game rồi chạy Uninstall.bat để khôi phục cấu hình khởi chạy ban đầu.",
        "pack": {
          "version": "v1.0.0",
          "url": "https://github.com/drak905/Drake-Trainer/raw/main/packages/SnakeCore-Trainer-Vietnamese-v1.zip",
          "summary": "Included with the trainer. Translates the built-in localization bundle and selected hardcoded screens, with Vietnamese glyphs from Noto Sans.",
          "summary_vi": "Tích hợp cùng trainer. Việt hóa bộ chuỗi gốc và một số màn hình có chữ viết trực tiếp trong mã, dùng phông Noto Sans hỗ trợ tiếng Việt."
        }
      },
      {
        "id": "symphonia",
        "title": "Symphonia",
        "version": "v1.0.0",
        "engine": "Unity 2019.1 (Mono)",
        "injection": "BepInEx 5.4.23.3 + HarmonyX Plugin (winhttp.dll)",
        "thumbnail": "assets/thumbnails/symphonia.jpg",
        "downloadUrl": "https://github.com/drak905/Drake-Trainer/raw/main/packages/Symphonia-Trainer-v1.zip",
        "repoFolder": "trainers/50.Symphonia",
        "hasTranslation": true,
        "translationName": "Vietnamese v1.0.0",
        "tags": [
          "Platformer",
          "Precision Platformer",
          "Music",
          "Unity",
          "BepInEx",
          "In-Game Menu",
          "Has Translation"
        ],
        "description": "Portable BepInEx 5 (v5.4.23.3) HarmonyX in-game trainer for Symphonia (GOG V1.0, gameId 2069516170, buildId 54533854502806685, Unity 2019.1.8 Mono x64). Deploys via winhttp.dll + BepInEx\\plugins\\SymphoniaTrainer.dll without modifying Symphonia.exe, UnityPlayer.dll, or Assembly-CSharp.dll, and renders a draggable top-right EN/VI IMGUI overlay (toggle with F11 / Insert, F12 switches menu language). Includes God Mode / Anti-Hazard rescue bounce (F1), +25 Music Fragments (F2), Unlimited Fragments >= 200 & Combo freeze (F3), Unlimited Jump & Air Dash (F4), 1.5x/2x/3x Move Speed cycle (F5), Items & Secrets ESP with FakeBloc alpha fade & bottom-left room pill (F6), Collect Room Fragments (F7), 2D Free Fly / No-Clip (F8), Warp to Next Zone (F9), and 0.5x Slow-Motion (F10). Coexists cleanly with Symphonia-Vietnamese-v1 via shared Symphonia_core_manifest.txt in any install or uninstall order.",
        "description_vi": "Trainer BepInEx 5 (v5.4.23.3) HarmonyX chạy ngay trong game cho Symphonia (bản GOG V1.0, gameId 2069516170, buildId 54533854502806685, Unity 2019.1.8 Mono x64). Nạp qua winhttp.dll + BepInEx\\plugins\\SymphoniaTrainer.dll, không chỉnh sửa Symphonia.exe, UnityPlayer.dll hay Assembly-CSharp.dll, đi kèm menu IMGUI song ngữ Anh/Việt kéo thả ở góc trên bên phải (nhấn F11 / Insert để ẩn/hiện, F12 đổi ngôn ngữ menu). Hỗ trợ Bất tử / Chống bẫy đẩy bật lên (F1), Cộng +25 Mảnh Nhạc (F2), Mảnh Nhạc (>= 200) & Combo vô hạn (F3), Nhảy & Lướt trên không vô hạn (F4), Tốc độ di chuyển 2.0x/3.0x/1.5x (F5), ESP hiện Mảnh Nhạc, Điểm Lưu, Cổng & làm mờ tường ẩn FakeBloc kèm thanh trạng thái góc dưới trái (F6), Gom mọi Mảnh Nhạc trong phòng (F7), Bay tự do No-Clip 2D (F8), Dịch chuyển khu vực tiếp theo (F9) và Làm chậm 0.5x (F10). Dùng chung lõi BepInEx qua Symphonia_core_manifest.txt với gói Symphonia-Vietnamese-v1 theo mọi thứ tự.",
        "features": [
          "God Mode / Anti-Hazard (F1): blocks Killzone.DeathPlayer & PlayerCharacter.Dead with upward hazard rescue bounce",
          "Add +25 Music Fragments (F2): adds +25 to CollectibleCombo.m_globalCounter (cap 9999) and refreshes timer",
          "Unlimited Fragments & Combo (F3): enforces m_globalCounter >= 200 and freezes combo expiration timer",
          "Unlimited Jump & Air Dash (F4): continuous mid-air jumps (m_hasJump / Jump(false)) & clears m_HasDashed cooldown",
          "Move Speed Multiplier (F5): cycles 2.0x -> 3.0x -> 1.5x -> 1.0x OFF across PlayerSettings ground/air speeds",
          "Items & Secrets ESP (F6): highlights Collectibles, FakeBloc secrets (fades hidden walls to alpha 0.25), CheckPoints & Teleporters + room pill",
          "Collect Room Fragments (F7): collects all uncollected Collectible items in the active room",
          "Free Fly / No-Clip Mode (F8): free 2D flight through walls/hazards via WASD / Arrow keys / controller stick",
          "Warp to Next Zone (F9): cycles across the 4 TeleporterSettings destinations with m_fadeEffect null-guard",
          "Slow-Motion 0.5x (F10): toggles Time.timeScale = 0.5f during active gameplay while respecting pause",
          "In-Game Panel (F11 / Insert) & EN/VI Menu Switch (F12)"
        ],
        "features_vi": [
          "Bất tử / Chống bẫy (F1): chặn Killzone.DeathPlayer & PlayerCharacter.Dead kèm bật nhảy cứu khi chạm bẫy",
          "Cộng +25 Mảnh Nhạc (F2): cộng +25 vào CollectibleCombo.m_globalCounter (tối đa 9999) và làm mới combo",
          "Mảnh Nhạc & Combo vô hạn (F3): giữ tổng mảnh >= 200 và đóng băng bộ đếm hết hạn combo",
          "Nhảy & Lướt trên không vô hạn (F4): nhảy liên tiếp trên không và xóa hồi chiêu m_HasDashed",
          "Tăng Tốc Độ Di Chuyển (F5): xoay vòng 2.0x -> 3.0x -> 1.5x -> 1.0x Tắt trên thông số PlayerSettings",
          "Hiện Vật Phẩm & Bí Mật ESP (F6): đánh dấu Mảnh Nhạc, tường ẩn FakeBloc (làm mờ alpha 0.25), Điểm Lưu, Cổng + thanh trạng thái",
          "Gom Mảnh Trong Phòng (F7): thu thập toàn bộ Mảnh Nhạc chưa nhặt trong phòng hiện tại",
          "Bay Tự Do No-Clip (F8): bay tự do 2D xuyên tường theo WASD / Phím mũi tên / cần analog",
          "Dịch Chuyển Khu Vực (F9): luân chuyển 4 cổng TeleporterSettings (an toàn khi m_fadeEffect chưa khởi tạo)",
          "Làm Chậm 0.5x (F10): bật/tắt Time.timeScale = 0.5f khi đang chơi mà không phá Pause",
          "Menu trong game (F11 / Insert) & Đổi ngôn ngữ EN/VI (F12)"
        ],
        "hotkeys": [
          {
            "key": "F1",
            "effect": "God Mode / Anti-Hazard (toggle): blocks Killzone.DeathPlayer & PlayerCharacter.Dead. A/B verified live: dead=(False->False), blocked=(0->1) ON vs dead=(False->True) OFF.",
            "effect_vi": "Bất tử / Chống bẫy (bật/tắt): chặn Killzone.DeathPlayer & PlayerCharacter.Dead. Kiểm chứng A/B trực tiếp: bật giữ dead=(False->False), blocked=(0->1); tắt thành dead=(False->True)."
          },
          {
            "key": "F2",
            "effect": "Add +25 Music Fragments (press). Verified live in Room 1-1: frags 0 -> 25.",
            "effect_vi": "Cộng +25 Mảnh Nhạc (bấm). Đã kiểm chứng trực tiếp tại Room 1-1: mảnh tăng 0 -> 25."
          },
          {
            "key": "F3",
            "effect": "Unlimited Fragments & Combo Lock (toggle): maintains frags >= 200 and freezes combo timer. Verified live: unlim=True, frags=200.",
            "effect_vi": "Mảnh Nhạc & Combo vô hạn (bật/tắt): giữ tổng mảnh >= 200 và đóng băng đồng hồ combo. Kiểm chứng trực tiếp: frags=200."
          },
          {
            "key": "F4",
            "effect": "Unlimited Jump & Air Dash (toggle). Verified mid-air in Room 1-1 (grounded=False): dashed=False, vy=7.00, jr=0->1.",
            "effect_vi": "Nhảy & Lướt vô hạn (bật/tắt). Đã kiểm chứng khi đang lơ lửng tại Room 1-1 (grounded=False): dashed=False, vy=7.00, jr=0->1."
          },
          {
            "key": "F5",
            "effect": "Move Speed Multiplier (cycle 2.0x -> 3.0x -> 1.5x -> OFF). Verified live: 5.0 -> 10.0 -> 15.0 -> 7.5 -> 5.0 -> 10.0.",
            "effect_vi": "Tăng Tốc Độ Di Chuyển (xoay vòng 2.0x -> 3.0x -> 1.5x -> Tắt). Đã kiểm chứng: 5.0 -> 10.0 -> 15.0 -> 7.5 -> 5.0 -> 10.0."
          },
          {
            "key": "F6",
            "effect": "Items & Secrets ESP (toggle): live markers in Room 1-1 (esp=15) & Room 2-7 (esp=43), FakeBloc alpha 0.25 & bottom-left pill hidden over menus.",
            "effect_vi": "Hiện Vật Phẩm & Bí Mật ESP (bật/tắt): đánh dấu ở Room 1-1 (esp=15) & Room 2-7 (esp=43), làm mờ FakeBloc (0.25) & tự ẩn khi mở menu."
          },
          {
            "key": "F7",
            "effect": "Collect Room Fragments (press). Verified live in Room 1-1: F7_COLLECTED=6, frags 200 -> 206.",
            "effect_vi": "Gom Mảnh Trong Phòng (bấm). Đã kiểm chứng tại Room 1-1: gom 6 mảnh (F7_COLLECTED=6, 200 -> 206)."
          },
          {
            "key": "F8",
            "effect": "Free Fly / No-Clip (toggle): verified fly=True and CharacterController2D.Teleport ((-232.5, 0.6) -> (-229.5, 2.6)).",
            "effect_vi": "Bay Tự Do / Xuyên Tường (bật/tắt): đã kiểm chứng fly=True và CharacterController2D.Teleport ((-232.5, 0.6) -> (-229.5, 2.6))."
          },
          {
            "key": "F9",
            "effect": "Warp to Next Zone (press). Verified live: F9_WARP=True transitioning Room 1-1 -> Room 2-7 pos=(418.0, 116.6).",
            "effect_vi": "Dịch Chuyển Khu Vực Tiếp Theo (bấm). Đã kiểm chứng trực tiếp: F9_WARP=True chuyển từ Room 1-1 sang Room 2-7."
          },
          {
            "key": "F10",
            "effect": "Slow-Motion 0.5x (toggle). Verified live: Time.timeScale toggled 1.00 -> 0.50 -> 1.00.",
            "effect_vi": "Làm Chậm 0.5x (bật/tắt). Đã kiểm chứng trực tiếp: Time.timeScale đổi 1.00 -> 0.50 -> 1.00."
          },
          {
            "key": "F11 / Insert",
            "effect": "Hide / Show the top-right draggable trainer overlay panel.",
            "effect_vi": "Ẩn / Hiện bảng điều khiển trainer kéo thả ở góc phải trên."
          },
          {
            "key": "F12",
            "effect": "Switch trainer menu language between English and Tiếng Việt (saved in drake.symphonia.trainer.cfg).",
            "effect_vi": "Chuyển đổi ngôn ngữ menu trainer giữa Tiếng Anh và Tiếng Việt (lưu trong drake.symphonia.trainer.cfg)."
          }
        ],
        "store": "GOG",
        "gameBuild": "GOG V1.0 (gameId 2069516170, buildId 54533854502806685, Unity 2019.1.8 Mono x64), Symphonia.exe SHA-256 2DEC7E7C...46DD5, UnityPlayer.dll 75BDAB7C...F3A603, Assembly-CSharp.dll ED428974...CC21ED, BepInEx 5.4.23.3",
        "gameBuild_vi": "Bản GOG V1.0 (gameId 2069516170, buildId 54533854502806685, Unity 2019.1.8 Mono x64), Symphonia.exe SHA-256 2DEC7E7C...46DD5, UnityPlayer.dll 75BDAB7C...F3A603, Assembly-CSharp.dll ED428974...CC21ED, BepInEx 5.4.23.3",
        "tested": "Verified live in GOG V1.0 windowed (1280x720) alongside Symphonia-Vietnamese-v1 across Main Menu, Settings, Controls, Credits, Pause Menu, Collectible Screen, and Room 1-1 / Room 2-7 gameplay (PrintWindow captures + SYMPHONIA_SELFTEST_LOG): F1 God Mode A/B (PlayerCharacter.Dead blocked dead=(False->False), blocked=(0->1) ON vs dead=(False->True) OFF), F2 (+25 frags 0->25), F3 (unlim=True, frags=200), F4 mid-air (grounded=False, dashed=False, vy=7.00, jr=0->1), F5 speed cycle (5.0->10.0->15.0->7.5->5.0->10.0), F6 ESP (15 in Room 1-1, 43 in Room 2-7, FakeBloc alpha 0.25, bottom-left pill suppressed over menus), F7 (6 collected, 200->206), F8 FreeFly (fly=True, teleport (-232.5,0.6)->(-229.5,2.6)), F9 Warp (Room 1-1->Room 2-7 pos=(418.0,116.6)), F10 Slow-Motion (1.00->0.50->1.00), F11 hide/show, F12 EN/VI switch, and quiet non-selftest launch (0 stray files). Hotkey actions during automation used opt-in SYMPHONIA_SELFTEST_CMD because the host desktop is locked against Win32 SendInput. Untested live: stepping into every Killzone collider individually (F1 checked via PlayerCharacter.Dead & Killzone.DeathPlayer inspection), physical WASD holds in FreeFly on the locked desktop (checked via Teleport & PrefixPlayerFixedUpdate inspection), PlaceIndication zone banner screenshots (hooked cleanly in code), and non-GOG builds (refused by SHA-256 check). Coexistence install/uninstall verified in both orders with 0 leftover files and exact vanilla hashes.",
        "tested_vi": "Đã kiểm chứng chạy thật trên bản GOG V1.0 chế độ cửa sổ (1280x720) cùng Symphonia-Vietnamese-v1 qua Menu Chính, Cài Đặt, Điều Khiển, Ghi Công, Tạm Dừng, Màn Mảnh Nhạc và gameplay Room 1-1 / Room 2-7 (ảnh chụp PrintWindow + SYMPHONIA_SELFTEST_LOG): F1 Bất tử A/B (bật chặn PlayerCharacter.Dead dead=(False->False), blocked=(0->1); tắt thành dead=(False->True)), F2 (+25 mảnh 0->25), F3 (frags=200), F4 nhảy/lướt trên không (grounded=False, dashed=False, vy=7.00, jr=0->1), F5 xoay tốc độ (5.0->10.0->15.0->7.5->5.0->10.0), F6 ESP (15 mốc tại Room 1-1, 43 tại Room 2-7, mờ FakeBloc 0.25, tự ẩn trên menu), F7 (gom 6 mảnh 200->206), F8 FreeFly (fly=True, dịch chuyển (-232.5,0.6)->(-229.5,2.6)), F9 Warp (Room 1-1->Room 2-7), F10 Làm chậm (1.00->0.50->1.00), F11 ẩn/hiện, F12 đổi EN/VI, và lần chạy thường không bật selftest (0 file lạ). Thao tác phím khi tự động hóa dùng biến thử nghiệm SYMPHONIA_SELFTEST_CMD do máy test bị khóa desktop chặn SendInput. Chưa kiểm chứng trực tiếp: chạm từng collider Killzone cụ thể ở các phòng sau (F1 đã kiểm qua hook & mã Killzone.DeathPlayer), giữ phím WASD thật khi FreeFly trên máy khóa desktop, ảnh chụp riêng biểu ngữ PlaceIndication (đã hook trong mã) và bản không phải GOG (bị từ chối bởi kiểm tra SHA-256). Đã thử cài/gỡ chung với gói Việt hóa theo cả hai thứ tự (0 file thừa, giữ nguyên mã băm gốc).",
        "warnings": [
          "Offline single-player GOG V1.0 only; builds with differing Symphonia.exe / Assembly-CSharp.dll SHA-256 hashes are refused.",
          "Back up HKCU\\Software\\DefaultCompany\\Symphonia before testing if you want to preserve clean preferences or save data.",
          "winhttp.dll / BepInEx 5 loader files may trigger false positives on strict heuristic antivirus scanners."
        ],
        "warnings_vi": [
          "Chỉ hỗ trợ bản GOG V1.0 chơi đơn offline; các bản khác mã băm Symphonia.exe / Assembly-CSharp.dll sẽ bị từ chối.",
          "Hãy sao lưu nhánh registry HKCU\\Software\\DefaultCompany\\Symphonia trước khi thử nếu muốn giữ save/tùy chọn sạch.",
          "Một số trình diệt virus có thể báo nhầm file nạp winhttp.dll / BepInEx 5."
        ],
        "install": [
          "Close Symphonia, download and extract Symphonia-Trainer-v1.zip anywhere on your PC.",
          "Double-click Install.bat (auto-detects GOG Registry 2069516170 and common game folders, or drag your game folder onto Install.bat).",
          "Launch Symphonia.exe or start via GOG Galaxy. Press F11 / Insert to toggle the menu and F12 for EN/VI."
        ],
        "install_vi": [
          "Đóng Symphonia, tải và giải nén Symphonia-Trainer-v1.zip vào bất kỳ thư mục nào.",
          "Bấm đúp Install.bat (tự nhận diện bản GOG qua Registry 2069516170 và ổ đĩa, hoặc kéo thả thư mục game vào cửa sổ).",
          "Mở Symphonia.exe hoặc qua GOG Galaxy. Bấm F11 / Insert để ẩn/hiện menu và F12 đổi EN/VI."
        ],
        "uninstall": "Close the game and run Uninstall.bat. Removes SymphoniaTrainer.dll and drake.symphonia.trainer.cfg cleanly, and removes the shared BepInEx core only if no other BepInEx plugin remains.",
        "uninstall_vi": "Đóng game rồi chạy Uninstall.bat. Xóa sạch SymphoniaTrainer.dll và drake.symphonia.trainer.cfg, và chỉ gỡ lõi BepInEx dùng chung khi không còn plugin nào khác.",
        "pack": {
          "version": "v1.0.0",
          "url": "https://github.com/drak905/Drake-Trainer/raw/main/packages/Symphonia-Vietnamese-v1.zip",
          "summary": "BepInEx 5 Vietnamese language pack (SymphoniaVietnamese.dll + SymphoniaVI\\{vi.tsv, UI_ControlsVI_XBox.png}, zero original game files modified). Translates all 52 LocalizationData keys, 5 PlaceIndicationData zone banners, 5 CollectibleCounterScreen noble ranks, and On/Off toggles, adding Tiếng Việt as the 3rd language (slot 2) in Settings -> Language (auto-selected on first run; protected against WaitForLocalisationInit fallback). Swaps BASKVILL (missing 18 Vietnamese diacritics) at runtime for dynamic OS serif Palatino Linotype, scales top banners & widens highlight dots cleanly, and displays UI_ControlsVI_XBox.png (1920x1080 RGBA) without index errors. Uninstall.bat resets PlayerPrefs Language >= 2 back to English (0). Title logo artwork, scrolling UI_CreditNames sheet, and personal names stay original; machine-assisted translation.",
          "summary_vi": "Gói Việt hóa dùng plugin BepInEx 5 (SymphoniaVietnamese.dll + SymphoniaVI\\{vi.tsv, UI_ControlsVI_XBox.png}, không sửa file gốc nào của game). Dịch đủ 52 khóa LocalizationData, 5 tên khu vực PlaceIndicationData, 5 cấp danh hiệu CollectibleCounterScreen và nhãn Bật/Tắt, thêm Tiếng Việt làm ngôn ngữ thứ 3 (ô 2) trong Cài đặt -> Ngôn ngữ (tự bật lần đầu và chặn WaitForLocalisationInit tự chuyển ngược về tiếng Pháp). Thay font BASKVILL (thiếu 18 dấu tiếng Việt) khi chạy bằng font serif hệ thống Palatino Linotype, cân chỉnh chiều rộng khung chọn & thu gọn banner tránh cắt chữ, đồng thời gắn sơ đồ điều khiển UI_ControlsVI_XBox.png (1920x1080). Uninstall.bat tự đặt lại PlayerPrefs Language >= 2 về Tiếng Anh (0). Logo ảnh gốc, bảng tên UI_CreditNames vẽ sẵn và tên riêng thành viên giữ nguyên; bản dịch có hỗ trợ máy."
        }
      },
      {
        "id": "disco-elysium",
        "title": "Disco Elysium: The Final Cut",
        "thumbnail": "assets/thumbnails/disco-elysium.jpg",
        "version": "v1.0.1",
        "engine": "Unity IL2CPP (Metal, macOS Universal)",
        "injection": "Native Proxy Dylib (GameAssembly.dylib) + Dear ImGui Metal + IL2CPP C API",
        "tags": [
          "RPG",
          "Detective",
          "Unity",
          "macOS",
          "Native C++",
          "ImGui Overlay",
          "In-Game Menu",
          "Has Translation"
        ],
        "hasTranslation": true,
        "translationName": "Vietnamese v1.3.0 (macOS, 100% Full Game)",
        "downloadUrl": "https://github.com/drak905/Drake-Trainer/raw/main/packages/DiscoElysium-Trainer-macOS-v1.zip",
        "repoFolder": "trainers/51.Disco-Elysium",
        "description": "Portable macOS Universal (arm64 + x86_64) in-game trainer for Disco Elysium: The Final Cut (ZA/UM, Epic Games StandaloneOSX build 1725997824, Unity 2020.3.12f1 IL2CPP, Metal). Replaces no original files permanently: installs a GameAssembly.dylib LC_REEXPORT_DYLIB proxy (preserving the original as GameAssembly.dylib.orig) with a bilingual Tiếng Việt / English Dear ImGui Metal menu (F9 / Insert / Cmd+Shift+M) and atomic mach_vm_remap / HDE64 detours. Disco Elysium has no jump mechanic, so unlimited jump does not exist and is not faked. Coexists cleanly with the macOS Vietnamese Language Pack (UnityPlayer.dylib proxy) in any install/uninstall order.",
        "description_vi": "Trainer macOS Universal (arm64 + x86_64) di động chạy ngay trong game cho Disco Elysium: The Final Cut (ZA/UM, bản Epic Games StandaloneOSX 1725997824, Unity 2020.3.12f1 IL2CPP, Metal). Không sửa vĩnh viễn file gốc: chép proxy GameAssembly.dylib LC_REEXPORT_DYLIB (sao lưu bản gốc thành GameAssembly.dylib.orig) với menu Dear ImGui Metal song ngữ Tiếng Việt / English (F9 / Insert / Cmd+Shift+M) và bộ hook mach_vm_remap / HDE64. Game Disco Elysium không có cơ chế nhảy nên không làm giả cheat nhảy. Dùng chung hoàn toàn với Gói Việt hóa macOS (proxy UnityPlayer.dylib) theo bất kỳ thứ tự cài/gỡ nào.",
        "features": [
          "In-game Metal ImGui menu (F9 / Insert / Cmd+Shift+M, bilingual VI/EN via F11)",
          "God Mode — no Health or Morale damage + auto-heal (F1)",
          "Add +100.00 Réal (F2)",
          "Unlimited Money (>= 9,999.00 Réal) & Healing Charges/Items (F3)",
          "Add +5 Skill Points & +500 XP + Level Up (F4)",
          "Character Move Speed x2 / adjustable 1.0x–4.0x (F5)",
          "Always Pass Skill Checks — White & Red (F6)",
          "Show All Items, Containers & Orbs on Map + Native Highlights (F7)",
          "Full Heal Health/Morale & Instant Finish Researching Thoughts (F8)",
          "Note: Disco Elysium has no jump mechanic; not faked"
        ],
        "features_vi": [
          "Menu Metal ImGui ngay trong game (F9 / Insert / Cmd+Shift+M, đổi VI/EN bằng F11)",
          "Bất tử Sinh lực & Tinh thần — chặn sát thương + tự hồi đầy (F1)",
          "Thêm +100.00 Réal (F2)",
          "Tiền vô hạn (>= 9,999.00 Réal) & Thuốc hồi Sinh lực/Tinh thần vô hạn (F3)",
          "Thêm +5 Điểm kỹ năng & +500 XP + Lên cấp (F4)",
          "Nhân đôi tốc độ di chuyển x2 / thanh trượt 1.0x–4.0x (F5)",
          "Luôn thành công Kiểm tra kỹ năng — White & Red (F6)",
          "Hiện mọi Vật phẩm, Hòm đồ & Quả cầu suy nghĩ + Bật viền sáng gốc (F7)",
          "Hồi đầy Sinh lực/Tinh thần & Hoàn tất ngay Suy nghĩ đang nghiên cứu (F8)",
          "Lưu ý: Disco Elysium không có cơ chế nhảy nên không làm giả"
        ],
        "hotkeys": [
          {
            "key": "F1",
            "effect": "God Mode (toggle): blocks Health (Endurance) & Morale (Volition) damage via CharacterManipulations, CharacterLuaFunctions, and Modifiable hooks.",
            "effect_vi": "Bất tử Sinh lực & Tinh thần (bật/tắt): chặn sát thương Endurance/Volition và tự động hồi đầy."
          },
          {
            "key": "F2",
            "effect": "Add +100.00 Réal (+10000 cents via PlayerCharacter.set_Money). Verified live: 0 -> 10000 cents.",
            "effect_vi": "Thêm +100.00 Réal (+10000 xu qua PlayerCharacter.set_Money). Đã kiểm chứng trực tiếp: 0 -> 10000 xu."
          },
          {
            "key": "F3",
            "effect": "Unlimited Money & Healing Items (toggle): maintains >= 999900 cents, >= 9 HP/MP healing charges, and prevents consumable loss. Verified live: real_cents -> 999900, charges -> 9/9.",
            "effect_vi": "Tiền & Thuốc vô hạn (bật/tắt): giữ >= 9,999.00 Réal, >= 9 lần hồi Sinh lực/Tinh thần và chặn hao vật phẩm tiêu hao. Đã kiểm chứng: real_cents -> 999900, charges -> 9/9."
          },
          {
            "key": "F4",
            "effect": "Add +5 Skill Points & +500 XP (calls HandleLevelUp). Verified live: SP 0 -> 11 (level 0 -> 6).",
            "effect_vi": "Thêm +5 Điểm kỹ năng & +500 XP (gọi HandleLevelUp). Đã kiểm chứng: SP 0 -> 11 (cấp 0 -> 6)."
          },
          {
            "key": "F5",
            "effect": "Character Move Speed x2 (toggle + 1.0x–4.0x slider in menu). Verified live: walk 1.14 -> 2.86 -> 1.14, run 2.00 -> 5.00 -> 2.00.",
            "effect_vi": "Tốc độ di chuyển x2 (bật/tắt + thanh trượt 1.0x–4.0x). Đã kiểm chứng: đi 1.14 -> 2.86 -> 1.14, chạy 2.00 -> 5.00 -> 2.00."
          },
          {
            "key": "F6",
            "effect": "Always Pass Skill Checks (toggle): forces SunshineRoller.Roll (CheckForced.SUCCESS, die1=6, die2=6) so active White/Red checks succeed.",
            "effect_vi": "Luôn thành công Kiểm tra kỹ năng (bật/tắt): ép SunshineRoller.Roll (6-6) giúp các lần kiểm tra White/Red luôn đạt."
          },
          {
            "key": "F7",
            "effect": "Show All Items & Interactables on Map (toggle): activates native MouseOverHighlight.UpdateHighlights(true) and draws world-to-screen tags on containers, interactables & orbs.",
            "effect_vi": "Hiện mọi Vật phẩm & Điểm tương tác (bật/tắt): bật viền sáng gốc toàn khu vực và vẽ nhãn tọa độ trên hòm đồ, vật thể tương tác & quả cầu suy nghĩ."
          },
          {
            "key": "F8",
            "effect": "Full Heal & Instant Finish Researching Thoughts (calls HealAllEndurance/HealAllVolition + CharacterThoughts.FixThought).",
            "effect_vi": "Hồi đầy Sinh lực/Tinh thần & Hoàn tất ngay Suy nghĩ đang nghiên cứu (HealAll + FixThought)."
          },
          {
            "key": "F9 / Insert / Cmd+Shift+M",
            "key_vi": "F9 / Insert / Cmd+Shift+M",
            "effect": "Show / hide the in-game Trainer Metal ImGui menu (417+ Metal frames rendered cleanly at 3840x2160).",
            "effect_vi": "Hiện / ẩn menu Trainer ImGui Metal ngay trong game (đã kiểm chứng dựng khung hình 3840x2160 mượt mà)."
          },
          {
            "key": "F11",
            "effect": "Switch Trainer menu language between Tiếng Việt and English (verified live 1 -> 0).",
            "effect_vi": "Đổi ngôn ngữ menu Trainer giữa Tiếng Việt và English (đã kiểm chứng 1 -> 0)."
          },
          {
            "key": "F12",
            "effect": "Write hook & telemetry report to disco_trainer_selftest.json & disco_trainer.log.",
            "effect_vi": "Ghi chẩn đoán trạng thái và hook ra disco_trainer_selftest.json & disco_trainer.log."
          }
        ],
        "store": "Epic Games (macOS)",
        "steamUrl": "https://store.steampowered.com/app/632470/Disco_Elysium__The_Final_Cut/",
        "gameBuild": "StandaloneOSX Epic build 1725997824 (Unity 2020.3.12f1 IL2CPP, Universal arm64 + x86_64; vanilla GameAssembly.dylib SHA-256 EE082078...A2C2)",
        "gameBuild_vi": "Bản StandaloneOSX Epic build 1725997824 (Unity 2020.3.12f1 IL2CPP, Universal arm64 + x86_64; GameAssembly.dylib gốc SHA-256 EE082078...A2C2)",
        "tested": "Tested live on Apple Silicon (macOS arm64) running together with DiscoElysium-Vietnamese-macOS-v1 v1.3.0. Verified with live screenshots: uniform-weight Vietnamese Main Menu (CHƠI MỚI / TẢI GAME / ẢNH GHÉP / TÙY CHỌN / THOÁT GAME across Barlow Semi Condensed + Spectral TMP SDF fonts with 0 bold diacritic mismatch and 0 missing glyph boxes), Archetype Selection screen (CHỌN NGUYÊN MẪU / TƯ DUY / NHẠY CẢM / CƠ BẮP / TỰ TẠO NHÂN VẬT + skill bonuses), actual New Game opening dialogue inside Whirling (NÃO BÒ SÁT CỔ ĐẠI / Ancient Reptilian Brain opening lines in crisp uniform Spectral serif Vietnamese + live HUD labels TÚI ĐỒ / TỦ SUY NGHĨ / TINH THẦN / SINH LỰC, 0 non-EOS errors in Player.log), Trainer Metal ImGui Vietnamese overlay (v1.0.1, 12/12 IL2CPP hooks), live SunshineRoller.WhiteCheck(CheckResult) F6 OFF/ON regression verification + de_hook_mac short-function guard check (cleanly rejects 8-byte PassiveCheck stub without corrupting WhiteCheck), Options -> Settings with intact inverting/selected highlights, Language dropdown visibly listing all 14 languages including '✓ TIẾNG VIỆT' (persistent index 13 in Settings.json), clean native dropdown switching (TIẾNG VIỆT <-> ENGLISH), live resolution switches (2560x1440 -> 3840x2160 -> 1920x1080 -> 2560x1440 via SoftMask/SoftMaskable buffer-resync hooks with 100% Settings ScrollView text intact), persistent restart restore, live Trainer F2/F3/F4/F5/F8/F11 checks, clean normal launch without selftest env vars (0 non-EOS errors in Player.log, ~80ms dict load of 79,558 entries, 23/23 pack hooks, 12/12 trainer hooks), and clean uninstall SHA-256 restoration. Not exercised live: Collage Mode screen, lethal damage under God Mode (F1), finished cooking thought (F8), world ESP labels (F7), and local x86_64 execution (no Rosetta 2; x86_64 slice compiled Universal).",
        "tested_vi": "Đã kiểm thử trực tiếp trên Apple Silicon (macOS arm64) chạy song song với gói Việt hóa macOS v1.3.0. Đã xác nhận qua ảnh chụp màn hình thực tế: Menu chính Tiếng Việt nét mảnh đồng đều (CHƠI MỚI / TẢI GAME / ẢNH GHÉP / TÙY CHỌN / THOÁT GAME qua 6 phông Barlow Semi Condensed + Spectral, không bị đậm chữ ơ/ớ/ả/ọ, 0 lỗi ô vuông □), màn hình Chọn Nguyên Mẫu (CHỌN NGUYÊN MẪU / TƯ DUY / NHẠY CẢM / CƠ BẮP / TỰ TẠO NHÂN VẬT), hộp thoại mở màn New Game thực tế (NÃO BÒ SÁT CỔ ĐẠI hiển thị phông Spectral đều nét sắc sảo + HUD TÚI ĐỒ / TỦ SUY NGHĨ / TINH THẦN / SINH LỰC, 0 lỗi ngoài EOS trong Player.log), menu Trainer Metal ImGui Tiếng Việt (v1.0.1, 12/12 hook IL2CPP), kiểm thử trực tiếp SunshineRoller.WhiteCheck(CheckResult) với F6 TẮT/BẬT và cơ chế chặn hook hàm quá ngắn trên PassiveCheck 8 byte, màn hình Tùy chọn -> Cài đặt giữ nguyên nút đảo màu, danh sách Ngôn ngữ 14 thứ tiếng có sẵn '✓ TIẾNG VIỆT' (chỉ số 13 trong Settings.json), chuyển qua lại TIẾNG VIỆT <-> ENGLISH khôi phục đúng phông gốc, đổi độ phân giải trực tiếp (2560x1440 -> 3840x2160 -> 1920x1080 -> 2560x1440), tự giữ ngôn ngữ khi khởi động lại, đọc trực tiếp F2/F3/F4/F5/F8/F11, mở game thường nạp 79.558 mục trong ~80ms với 23/23 hook gói Việt hóa và 12/12 hook trainer sạch lỗi. Chưa mở trực tiếp trong game: giao diện Collage Mode, nhận sát thương khi bật Bất tử (F1), suy nghĩ đang nghiên cứu (F8), nhãn F7 giữa game, và chạy lát x86_64 (máy không cài Rosetta 2; đã biên dịch Universal đủ 2 kiến trúc).",
        "warnings": [
          "macOS only (Windows release is not included in this entry). Back up ~/Library/Application Support/com.zaumstudio.discoelysium/SaveGames/ before testing.",
          "Offline single-player only. If Epic OAuth login is uncompleted on your Mac, launch via Epic Games Launcher if needed for cloud saves.",
          "No jump mechanic exists in Disco Elysium, so jump cheats are intentionally omitted."
        ],
        "warnings_vi": [
          "Chỉ dành cho macOS. Hãy sao lưu thư mục save ~/Library/Application Support/com.zaumstudio.discoelysium/SaveGames/ trước khi dùng.",
          "Chỉ dùng chơi đơn offline; hãy mở qua Epic Games Launcher nếu muốn đồng bộ save đám mây.",
          "Disco Elysium không có cơ chế nhảy nên không làm giả cheat nhảy."
        ],
        "install": [
          "Close Disco Elysium and unzip DiscoElysium-Trainer-macOS-v1.zip anywhere.",
          "Double-click Install.command (or run ./install.sh '/path/to/DiscoElysium' in Terminal) — automatically detects disco.app and backs up GameAssembly.dylib -> GameAssembly.dylib.orig.",
          "Launch Disco Elysium and press F9, Insert, or Cmd+Shift+M to open the menu (F11 switches Tiếng Việt / English)."
        ],
        "install_vi": [
          "Đóng Disco Elysium và giải nén DiscoElysium-Trainer-macOS-v1.zip vào bất kỳ đâu.",
          "Nhấp đúp Install.command (hoặc chạy ./install.sh '/duong/dan/DiscoElysium') — tự động tìm disco.app và sao lưu GameAssembly.dylib -> GameAssembly.dylib.orig.",
          "Mở Disco Elysium và nhấn F9, Insert hoặc Cmd+Shift+M để mở menu (F11 đổi Tiếng Việt / English)."
        ],
        "uninstall": "Close Disco Elysium and double-click Uninstall.command (or ./uninstall.sh): restores exact original GameAssembly.dylib SHA-256 from GameAssembly.dylib.orig without touching saves or the Vietnamese pack.",
        "uninstall_vi": "Đóng game và chạy Uninstall.command (hoặc ./uninstall.sh): khôi phục nguyên bản SHA-256 của GameAssembly.dylib từ GameAssembly.dylib.orig, không đụng tới save hay gói Việt hóa.",
        "pack": {
          "version": "v1.3.0",
          "url": "https://github.com/drak905/Drake-Trainer/raw/main/packages/DiscoElysium-Vietnamese-macOS-v1.zip",
          "summary": "macOS Universal UnityPlayer.dylib proxy injecting a native 'TIẾNG VIỆT' option ('Vietnamese', code 'vi', persistent Settings index 13) directly into Options -> Settings -> Language and Secondary Language (redirecting AssetBundles cleanly to English without unloading them), with 100% full-game Vietnamese translation built in (79,558 entries across ~1.13M words, <85ms startup hash load): ui_vi.tsv (5,718 UI, menus, options, character creation, archetypes, 4 abilities, 24 skills, items, thoughts, tasks/journal, actors/inner voices, area names, newspapers, credits, and Collage Mode terms) + dialogue_vi.tsv (73,840 story dialogues, Alternate1..4 lines, and skill-check tooltips across all 1,501 conversations). Builds 6 weight-matched bundled SIL OFL 1.1 2048x2048 56pt SDFAA dynamic TextMeshPro fonts (Barlow Semi Condensed Light/Regular/Medium/Bold + Spectral Regular/Bold, HideAndDontSave=61, 134/134 Vietnamese diacritics via m_CharacterLookupDictionary redirect). Hooks 23/23 methods including CollageLocalization.GetTranslation, Sunshine.ConversationLogger.OnConversationStart, and Coffee.UISoftMask (resyncing _SoftMaskTex on live resolution changes). Still supports custom .po/.tsv overrides in Application Support/.../DiscoElysiumVI/custom/ plus F10 / Cmd+Shift+V live EN<->VI toggle. Verified live on Apple Silicon arm64 in New Game opening story dialogue (NÃO BÒ SÁT CỔ ĐẠI), Archetype Selection, 14-language dropdown, EN<->VI toggle, live 2560x1440 <-> 3840x2160 <-> 1920x1080 switches, and clean normal boot.",
          "summary_vi": "Gói proxy UnityPlayer.dylib bản macOS Universal tích hợp trực tiếp tùy chọn 'TIẾNG VIỆT' ('Vietnamese', mã 'vi', chỉ số 13 lưu bền vững trong Settings.json) vào menu Tùy chọn -> Cài đặt -> Ngôn ngữ & Ngôn ngữ phụ, kèm bản dịch Tiếng Việt 100% toàn bộ trò chơi tích hợp sẵn (79.558 mục / ~1,13 triệu từ, nạp trong ~80ms): ui_vi.tsv (5.718 mục giao diện, menu, tùy chọn, tạo nhân vật, 4 thuộc tính, 24 kỹ năng nội tâm, vật phẩm, tủ suy nghĩ, nhiệm vụ/nhật ký, nhân vật/giọng nội tâm, tên địa điểm, báo giấy, credits và Collage Mode) + dialogue_vi.tsv (73.840 dòng hội thoại cốt truyện, câu thay thế Alternate1..4 và chú giải kỹ năng thuộc toàn bộ 1.501 cuộc đối thoại). Đóng gói 6 bộ phông động SIL OFL 1.1 2048x2048 56pt SDFAA đồng bộ từng độ đậm nhạt (Barlow Semi Condensed + Spectral, HideAndDontSave=61, 134/134 dấu thanh tiếng Việt qua m_CharacterLookupDictionary), hết hẳn lỗi đậm chữ ơ/ớ/ả/ọ và giữ nguyên shader đảo màu gốc. Hook 23/23 hàm gồm CollageLocalization.GetTranslation, ConversationLogger.OnConversationStart và Coffee.UISoftMask (tự đồng bộ _SoftMaskTex khi đổi độ phân giải trực tiếp). Hỗ trợ thêm file .po/.tsv ghi đè trong Application Support/.../custom/ và phím F10 / Cmd+Shift+V. Đã kiểm chứng trực tiếp trên Apple Silicon arm64 tại hội thoại mở màn New Game (NÃO BÒ SÁT CỔ ĐẠI), Chọn Nguyên Mẫu, 14 ngôn ngữ, đổi VI <-> EN và đổi độ phân giải."
        }
      },
      {
        "id": "agent-a",
        "title": "Agent A: A Puzzle in Disguise",
        "thumbnail": "assets/thumbnails/agent-a.jpg",
        "version": "v1.0.0",
        "engine": "Unity IL2CPP (Metal, macOS Universal)",
        "injection": "Native Proxy Dylib (GameAssembly.dylib) + Dear ImGui Metal + IL2CPP C API",
        "tags": [
          "Puzzle",
          "Point & Click",
          "Spy",
          "Unity",
          "macOS",
          "Native C++",
          "ImGui Overlay",
          "In-Game Menu",
          "Has Translation"
        ],
        "hasTranslation": true,
        "translationName": "Vietnamese v1.0.0 (macOS, 100% Full Game)",
        "downloadUrl": "https://github.com/drak905/Drake-Trainer/raw/main/packages/AgentA-Trainer-macOS-v1.zip",
        "repoFolder": "trainers/52.Agent-A",
        "description": "Portable macOS Universal (arm64 + x86_64) in-game trainer for Agent A: A Puzzle in Disguise (Yak & Co, Epic Games StandaloneOSX build 5.6.7.1443.mac, Unity 6000.3.26f1 IL2CPP, Metal). Replaces no original files permanently: installs a GameAssembly.dylib LC_REEXPORT_DYLIB proxy (preserving the original as GameAssembly.dylib.orig) with a bilingual Tiếng Việt / English Dear ImGui Metal menu (F9 / Insert / Cmd+Shift+M) running via AppDelegate.Update MethodInfo dispatch on Unity's main thread. Agent A is a static point-and-click puzzle game with no HP, currency/money, or jumping, so those are omitted rather than faked. Coexists cleanly with the macOS Vietnamese Language Pack (UnityPlayer.dylib proxy) in any install/uninstall order.",
        "description_vi": "Trainer macOS Universal (arm64 + x86_64) di động chạy ngay trong game cho Agent A: A Puzzle in Disguise (Yak & Co, bản Epic Games StandaloneOSX 5.6.7.1443.mac, Unity 6000.3.26f1 IL2CPP, Metal). Không sửa vĩnh viễn file gốc: chép proxy GameAssembly.dylib LC_REEXPORT_DYLIB (sao lưu bản gốc thành GameAssembly.dylib.orig) với menu Dear ImGui Metal song ngữ Tiếng Việt / English (F9 / Insert / Cmd+Shift+M) chạy an toàn trên luồng chính Unity qua MethodInfo của AppDelegate.Update. Vì Agent A là game giải đố trỏ-và-nhấp góc nhìn tĩnh không có HP, tiền hay nhảy, các cheat đó không bị làm giả. Chạy song song hoàn toàn với Gói Việt hóa macOS (proxy UnityPlayer.dylib) theo mọi thứ tự cài/gỡ.",
        "features": [
          "In-game Metal ImGui menu (F9 / Insert / Cmd+Shift+M, bilingual VI/EN via F11; F10 reserved for VI Pack)",
          "Freeze Speedrun Timer (F1)",
          "Collect All Items in Room (F2)",
          "Give Keys/Items Needed in Room & Give All 132 Items (F3)",
          "Solve Puzzles in Room (F4)",
          "Game Speed x2 / 1.0x–3.0x slider & Instant Transitions (F5)",
          "Show All Items, Puzzles, Doors & Hotspots ESP on screen (F6)",
          "Open Locked Doors & Skip Video/Cutscene (F7)",
          "Unlock All 31 Achievements/Missions & Chapter 1–5 Jump (F8)",
          "Note: Game has no HP, currency, or jump mechanic; not faked"
        ],
        "features_vi": [
          "Menu Metal ImGui ngay trong game (F9 / Insert / Cmd+Shift+M, đổi VI/EN bằng F11; chừa F10 cho Việt hóa)",
          "Đóng băng thời gian Speedrun (F1)",
          "Nhặt mọi vật phẩm trong phòng hiện tại (F2)",
          "Nhận chìa khóa cần trong phòng & Nhận toàn bộ 132 vật phẩm (F3)",
          "Giải xong câu đố trong phòng (F4)",
          "Tốc độ game x2 / thanh trượt 1.0x–3.0x & Chuyển cảnh tức thì (F5)",
          "Hiện mọi Vật phẩm, Câu đố, Cửa & Điểm tương tác ESP trên màn hình (F6)",
          "Mở khóa cửa & Bỏ qua video/cắt cảnh (F7)",
          "Mở toàn bộ 31 Thành tựu/Nhiệm vụ & Chuyển nhanh Chương 1–5 (F8)",
          "Lưu ý: Game không có máu, tiền tệ hay nhảy nên không làm giả"
        ],
        "hotkeys": [
          {
            "key": "F1",
            "effect": "Freeze Speedrun Timer (toggle): locks GameDataContainer.SetTotalPlaySeconds(0) and AppDelegate.set_totalPlayDuration(0.0f).",
            "effect_vi": "Đóng băng thời gian Speedrun (bật/tắt): giữ SetTotalPlaySeconds(0) và totalPlayDuration = 0."
          },
          {
            "key": "F2",
            "effect": "Collect All Items in Room: collects all active Collectables in CurrentScene (30 = Collected) and calls refreshInventoryCollectables(0).",
            "effect_vi": "Nhặt mọi vật phẩm trong phòng: đánh dấu toàn bộ Collectable trong phòng hiện tại đã thu thập và cập nhật túi đồ."
          },
          {
            "key": "F3",
            "effect": "Give Keys/Items Needed in Room (plus Give All 132 Items button in menu using sparse CollectableType enum enumeration 1..268).",
            "effect_vi": "Nhận chìa khóa cần trong phòng (kèm nút Nhận toàn bộ 132 vật phẩm trong menu theo enum CollectableType 1..268)."
          },
          {
            "key": "F4",
            "effect": "Solve Puzzles in Room: sets active Puzzles to Completed (40) and refreshes scene auto-state transitions.",
            "effect_vi": "Giải xong câu đố trong phòng: chuyển các Puzzle sang Completed (40) và cập nhật trạng thái phòng."
          },
          {
            "key": "F5",
            "effect": "Game Speed x2 (toggle + 1.0x–3.0x slider, pause-safe Time.timeScale multiplier) & Instant Transitions toggle in menu.",
            "effect_vi": "Tốc độ game x2 (bật/tắt + thanh trượt 1.0x–3.0x an toàn khi tạm dừng) & Chuyển cảnh tức thì trong menu."
          },
          {
            "key": "F6",
            "effect": "Show All Items, Puzzles, Portals & Hotspots ESP: projects SceneObjects via GameCamera.get_cam().WorldToScreenPoint with localized labels and required key hints.",
            "effect_vi": "Hiện mọi Vật phẩm, Câu đố, Cửa & Điểm tương tác ESP qua WorldToScreenPoint kèm tên và gợi ý vật phẩm mở khóa."
          },
          {
            "key": "F7",
            "effect": "Open Locked Doors & Skip Cutscene: opens closed Portals (40 = Open) and skips active videos/cutscenes.",
            "effect_vi": "Mở khóa cửa & Bỏ qua cắt cảnh: mở các Portal đang khóa và bỏ qua video/cắt cảnh đang phát."
          },
          {
            "key": "F8",
            "effect": "Unlock All 31 Achievements & Missions (MissionType 1..13 + AchievementCompleted 1..31), plus Chapter 1–5 jumps in menu.",
            "effect_vi": "Mở toàn bộ 31 Thành tựu & 13 Nhiệm vụ, kèm nút chuyển nhanh Chương 1–5 trong menu."
          },
          {
            "key": "F9 / Insert / Cmd+Shift+M",
            "key_vi": "F9 / Insert / Cmd+Shift+M",
            "effect": "Show / hide the in-game Trainer Metal ImGui menu (F10 left unconsumed for the Vietnamese Language Pack).",
            "effect_vi": "Hiện / ẩn menu Trainer ImGui Metal ngay trong game (chừa F10 cho Gói Việt hóa)."
          },
          {
            "key": "F11",
            "effect": "Switch Trainer menu language between Tiếng Việt and English (saved in agenta_trainer.ini).",
            "effect_vi": "Đổi ngôn ngữ menu Trainer giữa Tiếng Việt và English (lưu trong agenta_trainer.ini)."
          },
          {
            "key": "F12",
            "effect": "Write runtime diagnostics to agenta_trainer.log and agenta_trainer_selftest.json.",
            "effect_vi": "Ghi chẩn đoán trạng thái ra agenta_trainer.log và agenta_trainer_selftest.json."
          }
        ],
        "store": "Epic Games (macOS)",
        "gameBuild": "StandaloneOSX Epic build 5.6.7.1443.mac (Unity 6000.3.26f1 IL2CPP, Universal arm64 + x86_64; vanilla GameAssembly.dylib SHA-256 58E19704...FCC5)",
        "gameBuild_vi": "Bản StandaloneOSX Epic build 5.6.7.1443.mac (Unity 6000.3.26f1 IL2CPP, Universal arm64 + x86_64; GameAssembly.dylib gốc SHA-256 58E19704...FCC5)",
        "tested": "Tested live on Apple Silicon (macOS arm64) running alongside AgentA-Vietnamese-macOS-v1 v1.0.0: Trainer Metal ImGui overlay (3840x2160, Tahoma.ttf Vietnamese glyphs, hooks_ok=1/1 on AppDelegate.Update, 207+ Metal frames, AppKit sendEvent: hook, MENU/F1/F5/SPEED=2.5/F6/INSTANT/F11/F12 command-file toggles, guarded title no-op execution of F2/F3/F4/F7/F8/ALL_ITEMS/CHAPTER=1); Vietnamese Pack (9/9 IL2CPP hooks installed cleanly, 1,932 unique TSV entries loaded in ~1ms, 1,113 GlobalText + GlobalTextAppMain strings patched live, Roboto-Regular/Roboto-Bold resolved with 17 swaps/17 restores across EN<->VI toggles, persistent Language.BrazilianPortuguese=8); clean normal boot without selftest env vars (0 new crashes in DiagnosticReports, 0 non-EOS errors in Player.log); and clean uninstall/reinstall restoring exact vanilla GameAssembly.dylib and UnityPlayer.dylib SHA-256 hashes. Not tested interactively live: direct CLI launch without Epic Games Launcher halts at TitleLoginEpic (app_state=1, paused=1, timescale=0.00), so Chapter 1-5 gameplay mutations, ESP markers, achievement unlocks, SceneText/SceneObjectText swaps, and OptionsScreen button UI were verified at asset/metadata/method level rather than inside an Epic-authenticated gameplay session; x86_64 slice compiled Universal without Rosetta 2.",
        "tested_vi": "Đã kiểm thử trực tiếp trên Apple Silicon (macOS arm64) chạy song song với AgentA-Vietnamese-macOS-v1 v1.0.0: overlay Metal ImGui của Trainer (3840x2160, phông Tahoma.ttf đầy đủ dấu Tiếng Việt, hooks_ok=1/1 trên AppDelegate.Update, hơn 207 khung hình Metal, bật/tắt MENU/F1/F5/SPEED=2.5/F6/INSTANT/F11/F12, chạy an toàn F2/F3/F4/F7/F8/ALL_ITEMS/CHAPTER=1 ở màn hình Title); Gói Việt hóa (9/9 hook IL2CPP cài đặt sạch sẽ không bỏ qua hàm nào, nạp 1.932 mục TSV duy nhất trong ~1ms, vá trực tiếp 1.113 chuỗi GlobalText + GlobalTextAppMain, nhận diện Roboto-Regular/Roboto-Bold đổi và hoàn nguyên 17 mục phông giữa VI<->EN, lưu bền vững Language.BrazilianPortuguese=8); khởi động bình thường không lỗi ngoài EOS trong Player.log và 0 file crash; gỡ cài đặt/cài lại khôi phục nguyên bản SHA-256 của cả hai file gốc. Chưa thử tương tác trong màn chơi: mở trực tiếp qua CLI khi chưa qua Epic Games Launcher dừng tại TitleLoginEpic (app_state=1, paused=1), nên các tác vụ trong Chương 1-5, ESP, thành tựu, chuỗi SceneText/SceneObjectText và nút OptionsScreen được kiểm chứng ở mức dữ liệu/metadata/hàm thay vì chơi qua đăng nhập Epic; lát x86_64 đã biên dịch Universal chưa chạy thử Rosetta 2.",
        "warnings": [
          "macOS only (Windows release is not included). Back up ~/Library/Application Support/co.yakand.epic.agentaapuzzleindisguise/ before testing F3/F4/F7/F8 or chapter jumps.",
          "Offline single-player only. Launch through Epic Games Launcher so Epic authentication proceeds past TitleLoginEpic.",
          "Agent A has no player health/damage, currency, or jumping mechanics; those trainer cheats are intentionally omitted."
        ],
        "warnings_vi": [
          "Chỉ dành cho macOS. Hãy sao lưu thư mục save ~/Library/Application Support/co.yakand.epic.agentaapuzzleindisguise/ trước khi thử F3/F4/F7/F8 hoặc chuyển chương.",
          "Chỉ dùng chơi đơn offline. Cần mở game từ Epic Games Launcher để đăng nhập Epic vượt qua TitleLoginEpic.",
          "Agent A không có sinh lực, tiền hay cơ chế nhảy nên không làm giả các cheat này."
        ],
        "install": [
          "Close Agent A completely and unzip AgentA-Trainer-macOS-v1.zip anywhere.",
          "Double-click Install.command (or run ./install.sh '/path/to/AgentA' in Terminal) — automatically detects the game bundle and backs up GameAssembly.dylib -> GameAssembly.dylib.orig.",
          "Launch Agent A from Epic Games Launcher and press F9, Insert, or Cmd+Shift+M to toggle the menu (F11 switches Tiếng Việt / English)."
        ],
        "install_vi": [
          "Đóng game hoàn toàn và giải nén AgentA-Trainer-macOS-v1.zip vào bất kỳ đâu.",
          "Nhấp đúp Install.command (hoặc chạy ./install.sh '/duong/dan/AgentA') — tự động tìm thư mục game và sao lưu GameAssembly.dylib -> GameAssembly.dylib.orig.",
          "Mở Agent A qua Epic Games Launcher và nhấn F9, Insert hoặc Cmd+Shift+M để mở menu (F11 đổi Tiếng Việt / English)."
        ],
        "uninstall": "Close Agent A and double-click Uninstall.command (or ./uninstall.sh): restores exact original GameAssembly.dylib SHA-256 from GameAssembly.dylib.orig without touching saves or the Vietnamese pack.",
        "uninstall_vi": "Đóng game và chạy Uninstall.command (hoặc ./uninstall.sh): khôi phục nguyên bản SHA-256 của GameAssembly.dylib từ GameAssembly.dylib.orig, không đụng tới save hay gói Việt hóa.",
        "pack": {
          "version": "v1.0.0",
          "url": "https://github.com/drak905/Drake-Trainer/raw/main/packages/AgentA-Vietnamese-macOS-v1.zip",
          "summary": "macOS Universal UnityPlayer.dylib proxy hijacking the Latin-script Portuguese (Brazil) slot (PlatformLanguage.PortugueseBrazilian=115 / Language.BrazilianPortuguese=8, relabeled to 'Tiếng Việt') with 100% full-game Vietnamese translation (1,932 unique strings covering all 2,462 non-empty UI, mission, achievement, inventory, credit, puzzle, cutscene subtitle, diary, and clue slots; ~1ms hash load; puzzle keywords Onyx/ONYX/AZESUT preserved verbatim). Swaps partial-diacritic UI fonts cleanly to embedded Roboto-Regular / Roboto-Bold (134/134 Vietnamese glyphs, keeping AmericanTypewriter) with instant F10 / Cmd+Shift+V EN<->VI switching and full coexistence with the Trainer proxy.",
          "summary_vi": "Gói proxy UnityPlayer.dylib bản macOS Universal thay thế khe tiếng Bồ Đào Nha Brazil (PlatformLanguage.PortugueseBrazilian=115 / Language.BrazilianPortuguese=8, đổi nhãn nút thành 'Tiếng Việt') với bản dịch Tiếng Việt 100% toàn bộ trò chơi (1.932 chuỗi duy nhất phủ 2.462 mục giao diện, nhiệm vụ, thành tựu, vật phẩm, credits, câu đố, phụ đề cắt cảnh, nhật ký và manh mối; nạp ~1ms; giữ nguyên mật khẩu câu đố Onyx/ONYX/AZESUT). Tự chuyển phông thiếu dấu sang Roboto-Regular / Roboto-Bold đầy đủ 134/134 dấu Tiếng Việt (giữ nguyên AmericanTypewriter), hỗ trợ đổi nhanh F10 / Cmd+Shift+V và chạy song song với Trainer."
        }
      },
      {
        "id": "turmoil",
        "title": "Turmoil",
        "thumbnail": "assets/thumbnails/turmoil.jpg",
        "version": "v1.0.0",
        "engine": "Unity Mono (2020.3.47f1, Metal, macOS Universal)",
        "injection": "Native Proxy Dylib (libmonobdwgc-2.0.dylib) + Dear ImGui Metal + Mono C API",
        "tags": [
          "Simulation",
          "Strategy",
          "Management",
          "Unity",
          "macOS",
          "Native C++",
          "ImGui Overlay",
          "In-Game Menu",
          "Has Translation"
        ],
        "hasTranslation": true,
        "translationName": "Vietnamese v1.0.0 (macOS, 100% Full Game)",
        "downloadUrl": "https://github.com/drak905/Drake-Trainer/raw/main/packages/Turmoil-Trainer-macOS-v1.zip",
        "repoFolder": "trainers/53.Turmoil",
        "description": "Portable macOS Universal (arm64 + x86_64) in-game trainer for Turmoil (Gamious, Epic Games StandaloneOSX v3.2.15.1, Unity 2020.3.47f1 Mono, Metal). Replaces no original files permanently: installs a libmonobdwgc-2.0.dylib LC_REEXPORT_DYLIB proxy (preserving the original as libmonobdwgc-2.0.dylib.orig) exporting a mono_runtime_invoke main-thread dispatch wrapper with a bilingual Tiếng Việt / English Dear ImGui Metal menu (F9 / Insert / Cmd+Shift+M). Turmoil has no player HP or jump mechanic, so those are omitted cleanly rather than faked; instead, God Mode targets rig spills, spillage fines, level timer freeze (ExtraTime), refinery overheat/explosion, rock drilling cost, and magma heat resistance, plus Level & Town money, free purchases, town upgrades/artifacts/stocks, unit/drill & game speed, underground resource ESP, market prices, and fog uncover. Coexists cleanly with the macOS Vietnamese Language Pack (UnityPlayer.dylib proxy) in any install/uninstall order.",
        "description_vi": "Trainer macOS Universal (arm64 + x86_64) di động chạy ngay trong game cho Turmoil (Gamious, bản Epic Games StandaloneOSX v3.2.15.1, Unity 2020.3.47f1 Mono, Metal). Không sửa vĩnh viễn file gốc: chép proxy libmonobdwgc-2.0.dylib LC_REEXPORT_DYLIB (sao lưu bản gốc thành libmonobdwgc-2.0.dylib.orig) kèm bộ bọc mono_runtime_invoke trên luồng chính và menu Dear ImGui Metal song ngữ Tiếng Việt / English (F9 / Insert / Cmd+Shift+M). Game Turmoil không có máu nhân vật hay nhảy nên không làm giả; thay vào đó Bất tử chống tràn dầu, miễn phạt tràn dầu, đóng băng thời gian màn chơi (ExtraTime), chống quá nhiệt/nổ nhà máy lọc dầu, miễn phí khoan đá và kháng nhiệt mắc-ma, kèm cộng tiền Màn/Thị trấn, mua sắm $0 & kho đơn vị vô hạn, mở nâng cấp/cổ vật/51% cổ phần, tốc độ xe & mũi khoan x2, ESP tài nguyên ngầm, tăng giá dầu/xăng và mở sương mù. Chạy song song hoàn toàn với Gói Việt hóa macOS (proxy UnityPlayer.dylib) theo mọi thứ tự cài/gỡ.",
        "features": [
          "In-game Metal ImGui menu (F9 / Insert / Cmd+Shift+M, bilingual VI/EN via F11; F10 reserved for VI Pack)",
          "God Mode: No Oil Spills, Zero Fines, Freeze Level Timer, No Refinery Overheat & Heat Resistance (F1)",
          "Add Money +$50,000 in Level & Town (F2)",
          "Unlimited Money (>= $500,000), Free Purchases ($0), Zero Debt & Unlimited Units/Diamonds/Dynamite (F3)",
          "Unlock All Town Upgrades, Artifacts & 51% Majority Stocks (F4)",
          "Unit & Drill Speed x2 (1.0x–4.0x slider) + Pause-Safe Game Speed 1.0x–5.0x (F5)",
          "Show All Underground Resources & Magma (Hide Fog + Live ESP markers) (F6)",
          "High Oil & Petrol Market Prices $2.50+ (F7)",
          "Uncover All Fog & Max Unit Tiers / Capacities (F8)",
          "Note: Game has no player HP or jump mechanic; not faked"
        ],
        "features_vi": [
          "Menu Metal ImGui ngay trong game (F9 / Insert / Cmd+Shift+M, đổi VI/EN bằng F11; chừa F10 cho Việt hóa)",
          "Bất tử: Chống tràn dầu, Miễn phạt, Dừng hết giờ màn, Chống quá nhiệt lọc dầu & Kháng nhiệt (F1)",
          "Thêm +$50,000 tiền trong Màn chơi & Thị trấn (F2)",
          "Tiền vô hạn (>= $500,000), Mua $0, Xóa nợ & Vô hạn xe/kim cương/thuốc nổ (F3)",
          "Mở toàn bộ Nâng cấp Thị trấn, Cổ vật & 51% Cổ phần (F4)",
          "Tốc độ xe & mũi khoan x2 (1.0x–4.0x) + Tốc độ game 1.0x–5.0x (F5)",
          "Hiện toàn bộ Mỏ dầu, Khí, Nước, Kim cương, Cổ vật & Mắc-ma ESP (F6)",
          "Giá dầu & xăng thị trường cao $2.50+ (F7)",
          "Mở toàn bộ sương mù & Tối đa cấp/sức chứa (F8)",
          "Lưu ý: Game không có máu nhân vật hay nhảy nên không làm giả"
        ],
        "hotkeys": [
          {
            "key": "F1",
            "effect": "God Mode (toggle): zeroes RigSpillageChance/fines, extends LevelData.ExtraTime, disables refinery overheat/leaks, enables full HeatResistance, and zeroes RockDrillingCost (restorable).",
            "effect_vi": "Bất tử (bật/tắt): tắt tràn dầu và tiền phạt, giữ ExtraTime không hết giờ, tắt quá nhiệt nhà máy lọc dầu, kháng nhiệt mắc-ma và miễn phí khoan đá."
          },
          {
            "key": "F2",
            "effect": "Add Money +$50,000 in active Level (Level.CheatMoney) and/or Town ActivePlayer.Money (refreshes Town UI).",
            "effect_vi": "Thêm +$50,000 vào Màn đang chơi và/hoặc Tiền Thị trấn (cập nhật giao diện Thị trấn)."
          },
          {
            "key": "F3",
            "effect": "Unlimited Money, Free Purchases & Unlimited Units (toggle): maintains >= $500,000, >= 99 Diamonds/Dynamite/Rigs, zero Debt/LoanUnits, WagonHerd = 99, and $0 unit/upgrade prices (restorable).",
            "effect_vi": "Tiền & Vật phẩm vô hạn + Mua $0 (bật/tắt): giữ >= $500,000, >= 99 Kim cương/Thuốc nổ/Giàn khoan, xóa nợ, WagonHerd = 99 và giá $0."
          },
          {
            "key": "F4",
            "effect": "Unlock All Town Upgrades, Artifacts & 51% Majority Stocks (Campaign.Upgrades -> ActivePlayer.OwnedUpgrades, MainStreet.CheatArtifacts, ActivePlayer.Stocks >= 51).",
            "effect_vi": "Mở toàn bộ Nâng cấp Thị trấn, Cổ vật DLC và nâng Cổ phần lên >= 51%."
          },
          {
            "key": "F5",
            "effect": "Unit & Drill Speed x2 (toggle + 1.0x–4.0x slider scaling Wagons, Dowsers, Moles, Pipe Drill/Transfer & Refinery Speed from cached Fix32 baseline) + Game Speed toggle/slider (1.0x–5.0x Time.timeScale).",
            "effect_vi": "Tốc độ xe & mũi khoan x2 (bật/tắt + thanh trượt 1.0x–4.0x, tự hoàn về 1.0x khi tắt) + Tốc độ game 1.0x–5.0x."
          },
          {
            "key": "F6",
            "effect": "Show All Underground Oil, Gas, Water, Diamonds, Artifacts, Gems & Magma (toggle): hides GroundForegroundScript fog + CheatShowGround + draws live world-to-screen ESP tags.",
            "effect_vi": "Hiện toàn bộ tài nguyên ngầm & Mắc-ma (bật/tắt): ẩn lớp sương mù + CheatShowGround + vẽ nhãn tọa độ ESP trực tiếp."
          },
          {
            "key": "F7",
            "effect": "High Oil & Petrol Market Prices ($2.50+, toggle): boosts Left/Right Inc. price increments >= $2.50 so normal sales earn massive persistent campaign money.",
            "effect_vi": "Giá dầu & xăng cao >= $2.50 (bật/tắt): tăng hệ số giá ở Left Inc. và Right Inc. giúp bán dầu thu lãi lớn bền vững."
          },
          {
            "key": "F8",
            "effect": "Uncover All Fog & Max Unit Tiers/Capacities: calls Ground.UncoverRange across map and maxes WagonTier, Elbow drills, Pipe/Silo tiers and capacities.",
            "effect_vi": "Mở sạch sương mù bản đồ & nâng cấp tối đa Xe ngựa, Mũi khoan ống, Đường ống và Sức chứa."
          },
          {
            "key": "F9 / Insert / Cmd+Shift+M",
            "key_vi": "F9 / Insert / Cmd+Shift+M",
            "effect": "Show / hide the in-game Trainer Metal ImGui menu (F10 left unconsumed for the Vietnamese Language Pack).",
            "effect_vi": "Hiện / ẩn menu Trainer ImGui Metal ngay trong game (chừa F10 cho Gói Việt hóa)."
          },
          {
            "key": "F11",
            "effect": "Switch Trainer menu language between Tiếng Việt and English (saved in turmoil_trainer.ini).",
            "effect_vi": "Đổi ngôn ngữ menu Trainer giữa Tiếng Việt và English (lưu trong turmoil_trainer.ini)."
          },
          {
            "key": "F12",
            "effect": "Write runtime diagnostics to turmoil_trainer.log and turmoil_trainer_selftest.json.",
            "effect_vi": "Ghi chẩn đoán trạng thái ra turmoil_trainer.log và turmoil_trainer_selftest.json."
          }
        ],
        "store": "Epic Games (macOS)",
        "gameBuild": "StandaloneOSX Epic v3.2.15.1 (Unity 2020.3.47f1 Mono, Universal arm64 + x86_64; vanilla libmonobdwgc-2.0.dylib SHA-256 54DE88C4...990)",
        "gameBuild_vi": "Bản StandaloneOSX Epic v3.2.15.1 (Unity 2020.3.47f1 Mono, Universal arm64 + x86_64; libmonobdwgc-2.0.dylib gốc SHA-256 54DE88C4...990)",
        "tested": "Tested live on Apple Silicon (macOS arm64) running alongside Turmoil-Vietnamese-macOS-v1 v1.0.0: Trainer (libmonobdwgc-2.0.dylib proxy, resolved_ok=1 missing=0 hooks=5/5 across StartupScreen/GameUpdateManager/MainStreet/LevelScript, Metal ImGui 3840x2160 with Tahoma.ttf Vietnamese glyphs across both presentDrawable: and CVDisplayLink CAMetalLayer nextDrawable + addScheduledHandler: [framebufferOnly=YES/NO] swapchain paths, AppKit sendEvent: hook on PlayerApplication, first Unity main-thread tick fired on StartupScene/MainMenuScene; CVDisplayLink + blit-copy + presentDrawable Metal harness verified 7/7 single-pass swapchain frames with 0 Metal errors, and command-file toggles F1/F3/F5/SPEED=2.5/F6/F7/F11/F12/MENU verified with clean ON->OFF restoration); Vietnamese Pack (UnityPlayer.dylib proxy coexisting via mono_runtime_invoke hook on libmonobdwgc-2.0.dylib.orig, 2,011 TSV entries loaded in 1ms, Spectral-Regular/Spectral-Bold 2048x2048 SDFAA dynamic TMP fonts built with 134/134 Vietnamese diacritics, native 16th 'Tiếng Việt' button cloned into LanguageSettingsMenu.AllLanguages [btns=16], 1,251 font swaps / 1,252 restores / 2 hardcoded UI fixes verified, default Tiếng Việt boot verified across StartupScene & MainMenuScene); clean normal boot without selftest env vars (0 new crashes, 0 non-EOS errors in Player.log); and clean uninstall/reinstall restoring exact vanilla libmonobdwgc-2.0.dylib & UnityPlayer.dylib SHA-256 hashes. Honest limitation: direct CLI launch exits at ~1.85s via EOSManager.Login() (missing Epic Launcher -AUTH_PASSWORD/-epicsandboxid) after loading MainMenuScene, so interactive in-Town, in-Level, and live-Epic CVDisplayLink frames require launching from Epic Games Launcher; x86_64 slices compiled Universal without Rosetta 2.",
        "tested_vi": "Đã kiểm thử trực tiếp trên Apple Silicon (macOS arm64) chạy song song với Turmoil-Vietnamese-macOS-v1 v1.0.0: Trainer (proxy libmonobdwgc-2.0.dylib, resolved_ok=1 missing=0 hooks=5/5 trên StartupScreen/GameUpdateManager/MainStreet/LevelScript, overlay Metal ImGui 3840x2160 với phông Tahoma.ttf Tiếng Việt hỗ trợ cả presentDrawable: lẫn đường truyền CVDisplayLink CAMetalLayer nextDrawable + addScheduledHandler: [framebufferOnly=YES/NO], AppKit sendEvent: trên PlayerApplication; mô phỏng Metal CVDisplayLink/blit-copy/presentDrawable đạt 7/7 frame sạch 0 lỗi, bật/tắt hoàn nguyên F1/F3/F5/SPEED=2.5/F6/F7/F11/F12/MENU sạch sẽ); Gói Việt hóa (proxy UnityPlayer.dylib hook đồng thời vào libmonobdwgc-2.0.dylib.orig, nạp 2.011 mục TSV trong 1ms, dựng 2 bộ phông động Spectral SDFAA 2048x2048 đủ 134/134 dấu, nhân bản nút thứ 16 'Tiếng Việt' trong AllLanguages [btns=16], đổi/khôi phục 1.251/1.252 lần phông và 2 chuỗi cứng, tự kích hoạt Tiếng Việt khi mở game); khởi động thường 0 file crash, 0 lỗi ngoài EOS trong Player.log; gỡ cài đặt/cài lại khôi phục nguyên bản SHA-256 của cả hai dylib. Hạn chế trung thực: mở trực tiếp từ CLI khi chưa qua Epic Games Launcher thoát ở ~1.85s tại EOSManager.Login() sau khi nạp MainMenuScene, nên tác vụ trong Màn chơi/Thị trấn và CVDisplayLink trực tiếp cần mở qua Epic Games Launcher; lát x86_64 đã biên dịch Universal chưa chạy thử Rosetta 2.",
        "warnings": [
          "macOS only (Windows release is not included). Back up ~/Library/Application Support/com.Gamious.Turmoil/ before using F4 town unlocks on an important campaign save.",
          "Offline single-player only. Launch through Epic Games Launcher so Epic authentication proceeds past EOSManager.Login().",
          "Turmoil has no player HP/damage or jump mechanics; God Mode targets oil spills, fines, timer freeze, and refinery overheat instead."
        ],
        "warnings_vi": [
          "Chỉ dành cho macOS. Hãy sao lưu ~/Library/Application Support/com.Gamious.Turmoil/ trước khi dùng F4 mở hết nâng cấp trên save chiến dịch chính.",
          "Chỉ dùng chơi đơn offline; cần mở qua Epic Games Launcher để đăng nhập Epic vượt qua EOSManager.Login().",
          "Turmoil không có máu nhân vật hay nhảy; Bất tử tập trung chống tràn dầu, miễn phạt, dừng hết giờ và chống quá nhiệt nhà máy lọc dầu."
        ],
        "install": [
          "Close Turmoil completely and unzip Turmoil-Trainer-macOS-v1.zip anywhere.",
          "Double-click Install.command (or run ./install.sh '/path/to/TurmoilJIZtC' in Terminal) — automatically detects Turmoil.app and backs up libmonobdwgc-2.0.dylib -> libmonobdwgc-2.0.dylib.orig.",
          "Launch Turmoil from Epic Games Launcher and press F9, Insert, or Cmd+Shift+M to toggle the menu (F11 switches Tiếng Việt / English)."
        ],
        "install_vi": [
          "Đóng game hoàn toàn và giải nén Turmoil-Trainer-macOS-v1.zip vào bất kỳ đâu.",
          "Nhấp đúp Install.command (hoặc chạy ./install.sh '/duong/dan/TurmoilJIZtC') — tự động tìm Turmoil.app và sao lưu libmonobdwgc-2.0.dylib -> libmonobdwgc-2.0.dylib.orig.",
          "Mở Turmoil qua Epic Games Launcher và nhấn F9, Insert hoặc Cmd+Shift+M để mở menu (F11 đổi Tiếng Việt / English)."
        ],
        "uninstall": "Close Turmoil and double-click Uninstall.command (or ./uninstall.sh): restores exact original libmonobdwgc-2.0.dylib SHA-256 from libmonobdwgc-2.0.dylib.orig without touching saves or the Vietnamese pack.",
        "uninstall_vi": "Đóng game và chạy Uninstall.command (hoặc ./uninstall.sh): khôi phục nguyên bản SHA-256 của libmonobdwgc-2.0.dylib từ libmonobdwgc-2.0.dylib.orig, không đụng tới save hay gói Việt hóa.",
        "pack": {
          "version": "v1.0.0",
          "url": "https://github.com/drak905/Drake-Trainer/raw/main/packages/Turmoil-Vietnamese-macOS-v1.zip",
          "summary": "macOS Universal UnityPlayer.dylib proxy injecting a native 16th 'Tiếng Việt' language option ('vietnamese') into LanguageSettings and LanguageSettingsMenu.AllLanguages (4x4 grid slot #16), with 100% full-game Vietnamese translation built in (2,011 entries / 17,614+ words covering base game, The Heat Is On DLC, Deeper Underground DLC, Multiplayer, Weekly Challenges, Saloon minigames, Mayor's tips, Credits, and 3 hardcoded UI strings; ~1ms hash load; all @{...}/{Confirm}/TMP tags preserved). Renders uniformly with bundled SIL OFL 1.1 Spectral-Regular & Spectral-Bold 2048x2048 SDFAA dynamic TMP fonts (134/134 Vietnamese diacritics, keeping CJK/Cyrillic language buttons intact), handles legacy UI.Text CursorTooltips, persists cleanly via PlayerPrefs('TurmoilVI.Enabled') so uninstalling never breaks startup, toggles live via F10 / Cmd+Shift+V, and coexists with the Mono Trainer proxy.",
          "summary_vi": "Gói proxy UnityPlayer.dylib bản macOS Universal thêm trực tiếp tùy chọn ngôn ngữ thứ 16 'Tiếng Việt' ('vietnamese') vào LanguageSettings và lưới 4x4 của LanguageSettingsMenu.AllLanguages, kèm bản dịch Tiếng Việt 100% toàn bộ trò chơi (2.011 mục / >17.614 từ phủ game gốc, cả 2 DLC The Heat Is On & Deeper Underground, Multiplayer, thử thách hằng tuần, trò chơi nhỏ Quán rượu, mẹo Thị trưởng, credits và 3 chuỗi UI cứng; nạp ~1ms; giữ nguyên toàn bộ thẻ @{...}/{Confirm}/TMP). Dùng bộ phông động SDFAA Spectral Regular & Bold (SIL OFL 1.1, 2048x2048, 134/134 dấu Tiếng Việt đồng đều nét chữ), giữ nguyên nút CJK/Cyrillic, hỗ trợ đổi phông cho chú giải UI.Text cổ điển, lưu bằng PlayerPrefs('TurmoilVI.Enabled') an toàn khi gỡ cài đặt, chuyển nhanh F10 / Cmd+Shift+V và chạy song song với Trainer."
        }
      },
      {
        "id": "dungeon-clawler",
        "title": "Dungeon Clawler",
        "thumbnail": "assets/thumbnails/dungeon-clawler.jpg",
        "version": "v1.0.0",
        "engine": "Unity 6000.0.58f2 (Mono x64)",
        "injection": "BepInEx 5.4.23.3 + HarmonyX Plugin (winhttp.dll)",
        "tags": [
          "Roguelike",
          "Deckbuilder",
          "Unity",
          "BepInEx",
          "Harmony",
          "In-Game Menu",
          "Has Translation"
        ],
        "hasTranslation": true,
        "translationName": "Vietnamese v1.0.0 (100% Full Game — 1,437 terms)",
        "downloadUrl": "https://github.com/drak905/Drake-Trainer/raw/main/packages/DungeonClawler-Trainer-v1.zip",
        "repoFolder": "trainers/54.Dungeon-Clawler",
        "description": "Portable BepInEx 5 + HarmonyX in-game trainer for Dungeon Clawler (Stray Fawn Studio, Epic Games Store build, Unity 6000.0.58f2 Mono x64). Modifies zero original game files: verifies EXE & DungeonClawler.dll SHA-256, provides a draggable bilingual VI/EN IMGUI overlay (F11/Insert), and coexists cleanly with DungeonClawler-Vietnamese-v1 via shared BepInEx core manifest.",
        "description_vi": "Trainer BepInEx 5 + HarmonyX di động chạy ngay trong game cho Dungeon Clawler (Stray Fawn Studio, bản Epic Games Store, Unity 6000.0.58f2 Mono x64). Không chỉnh sửa bất kỳ tệp gốc nào của game: kiểm tra SHA-256 của EXE và DungeonClawler.dll, có menu IMGUI kéo thả song ngữ VI/EN (F11/Insert) và chạy song song hoàn toàn với gói Việt hóa qua manifest lõi BepInEx dùng chung.",
        "features": [
          "God Mode (F1)",
          "Add +500 Gold (F2)",
          "Unlimited Drops / Zero Round Limit (F3)",
          "Unlimited Money & Free Shop (F4)",
          "Move & Game Speed x2 / x3 / x1.5 (F5)",
          "Show All Items & Map Rooms ESP (F6)",
          "One-Hit Kill (F7)",
          "Super Magnet / 100% Crit / +100 Luck (F8)",
          "Full Heal + 50 Block (F9)",
          "Spawn +3 Upgraded Items (F10)",
          "Hide / Show Draggable Menu (F11 / Insert)",
          "Menu Language VI / EN (F12)"
        ],
        "features_vi": [
          "Bất tử / God Mode (F1)",
          "Cộng +500 Vàng (F2)",
          "Thả càng không giới hạn (F3)",
          "Tiền vô hạn & Mua đồ miễn phí (F4)",
          "Tăng tốc độ gắp & game x2 / x3 / x1.5 (F5)",
          "Hiện toàn bộ vật phẩm & phòng trên bản đồ ESP (F6)",
          "Hạ gục 1 đòn (F7)",
          "Siêu Nam châm / 100% Chí mạng / +100 May mắn (F8)",
          "Hồi đầy máu & +50 Giáp (F9)",
          "Thả +3 Vật phẩm nâng cấp vào máy (F10)",
          "Ẩn / Hiện menu kéo thả (F11 / Insert)",
          "Đổi ngôn ngữ Menu VI / EN (F12)"
        ],
        "hotkeys": [
          {
            "key": "F1",
            "effect": "God Mode: blocks damage to Fighter & Pet and prevents Fighter.Die.",
            "effect_vi": "Bất tử: chặn toàn bộ sát thương lên người chơi & thú cưng và ngăn chết."
          },
          {
            "key": "F2",
            "effect": "Add +500 Gold via official Game.AddCurrency (updates UI & save).",
            "effect_vi": "Cộng +500 Vàng qua hàm gốc Game.AddCurrency (đồng bộ UI & bản lưu)."
          },
          {
            "key": "F3",
            "effect": "Unlimited Drops: freezes round counter and claw timer (authentic equivalent of unlimited jump).",
            "effect_vi": "Thả càng không giới hạn: đóng băng số lượt thả và bộ đếm thời gian (tương đương nhảy không giới hạn)."
          },
          {
            "key": "F4",
            "effect": "Unlimited Money & Free Shop: HasCurrency always true, RemoveCurrency skipped, coin floor 9,999.",
            "effect_vi": "Tiền vô hạn & Mua miễn phí: mua đồ không tốn tiền, giữ xu tối thiểu 9.999."
          },
          {
            "key": "F5",
            "effect": "Speed Multiplier: cycles 2.0x -> 3.0x -> 1.5x -> OFF across claw speed and game speed.",
            "effect_vi": "Tăng tốc độ: xoay vòng 2.0x -> 3.0x -> 1.5x -> TẮT cho cả càng gắp và hoạt ảnh trận đấu."
          },
          {
            "key": "F6",
            "effect": "Items & Map ESP: labels all items inside the claw machine (with rarity colors) and all rooms on the map.",
            "effect_vi": "ESP Vật phẩm & Bản đồ: hiện tên/độ hiếm mọi vật phẩm trong máy gắp và mọi phòng trên bản đồ."
          },
          {
            "key": "F7",
            "effect": "One-Hit Kill: deals 999,999 damage to enemies.",
            "effect_vi": "Hạ gục 1 đòn: gây 999.999 sát thương lên kẻ địch."
          },
          {
            "key": "F8",
            "effect": "Super Stats: 2.5x Magnetism, 100% Crit, +100 Luck, >=50% Duplication (restores on OFF).",
            "effect_vi": "Siêu chỉ số: Nam châm 2.5x, Chí mạng 100%, May mắn +100, Nhân bản >=50% (phục hồi khi tắt)."
          },
          {
            "key": "F9",
            "effect": "Full Heal + 50 Block.",
            "effect_vi": "Hồi đầy máu & +50 Giáp."
          },
          {
            "key": "F10",
            "effect": "Spawn +3 random upgraded items into the active claw machine.",
            "effect_vi": "Thả thêm +3 vật phẩm nâng cấp ngẫu nhiên vào máy gắp."
          },
          {
            "key": "F11 / Insert",
            "effect": "Hide / Show the draggable trainer menu.",
            "effect_vi": "Ẩn / Hiện bảng menu trainer."
          },
          {
            "key": "F12",
            "effect": "Switch menu language between Tiếng Việt and English.",
            "effect_vi": "Đổi ngôn ngữ menu giữa Tiếng Việt và English."
          }
        ],
        "install": [
          "Close Dungeon Clawler and unzip DungeonClawler-Trainer-v1.zip anywhere.",
          "Double-click Install.bat (auto-detects Epic Games install or drag the game folder onto it).",
          "Start Dungeon Clawler via Epic Games Launcher. Press F11 / Insert to toggle the menu."
        ],
        "install_vi": [
          "Đóng Dungeon Clawler và giải nén DungeonClawler-Trainer-v1.zip vào bất kỳ đâu.",
          "Nhấp đúp Install.bat (tự tìm thư mục Epic Games hoặc kéo thả thư mục game vào).",
          "Mở game qua Epic Games Launcher. Nhấn F11 / Insert để ẩn/hiện menu."
        ],
        "uninstall": "Close the game and double-click Uninstall.bat. Removes trainer files and removes the shared BepInEx core only when no other plugin remains.",
        "uninstall_vi": "Đóng game và nhấp đúp Uninstall.bat. Xóa trainer và chỉ gỡ lõi BepInEx dùng chung khi không còn plugin nào khác.",
        "warnings": [
          "Offline single-player only. Built for the Epic Games Store Unity 6000.0.58f2 Mono x64 build (verified by SHA-256).",
          "Dungeon Clawler has no jumping mechanic; F3 (Unlimited Drops) serves as the equivalent.",
          "Launch through Epic Games Launcher for Epic authentication past the intro video."
        ],
        "warnings_vi": [
          "Chỉ dùng chơi đơn offline cho bản Epic Games Store Unity 6000.0.58f2 Mono x64 (đã kiểm tra SHA-256).",
          "Dungeon Clawler không có cơ chế nhảy; phím F3 (Thả càng không giới hạn) thay thế tương đương.",
          "Cần mở qua Epic Games Launcher để vượt qua bước đăng nhập Epic sau video mở đầu."
        ],
        "verification": "Verified via automated BepInEx 5.4.23.3 + Doorstop 4.4.0 boot self-test (PASS_READY_FOR_HUMAN on Unity 6000.0.58f2, 4/4 reflection checks passed, zero Harmony exceptions, original EXE & DLL SHA-256 untouched). Interactive Epic in-run testing requires launching via Epic Games Launcher.",
        "verification_vi": "Đã xác minh qua khởi động tự động BepInEx 5.4.23.3 + Doorstop 4.4.0 (PASS_READY_FOR_HUMAN trên Unity 6000.0.58f2, đạt 4/4 kiểm tra reflection, 0 ngoại lệ Harmony, nguyên vẹn SHA-256 tệp gốc). Thử nghiệm tương tác trong trận cần mở qua Epic Games Launcher.",
        "pack": {
          "version": "v1.0.0",
          "url": "https://github.com/drak905/Drake-Trainer/raw/main/packages/DungeonClawler-Vietnamese-v1.zip",
          "summary": "Full-game Vietnamese localization (1,437 / 1,437 I2.Loc terms, 0 placeholder/tag mismatches) injected at runtime via BepInEx 5 + HarmonyX with bundled dynamic SDFAA Noto Sans Regular & Bold fallback fonts. Zero original files modified; displays cleanly as Tiếng Việt in Options → Language and coexists with the trainer.",
          "summary_vi": "Bản Việt hóa 100% toàn bộ trò chơi (1.437 / 1.437 mục I2.Loc, 0 lỗi thẻ/biến) nạp trực tiếp lúc chạy qua BepInEx 5 + HarmonyX kèm bộ phông động SDFAA Noto Sans Regular & Bold. Không sửa tệp gốc; hiển thị gọn là Tiếng Việt trong Cài đặt → Ngôn ngữ và chạy song song với Trainer."
        }
      },
      {
        "id": "beacon-pines",
        "title": "Beacon Pines",
        "thumbnail": "assets/thumbnails/beacon-pines.jpg",
        "version": "v1.0.0",
        "engine": "Unity 2021.3.6f1 (Mono x86)",
        "injection": "BepInEx 5.4.23.3 x86 + HarmonyX (winhttp.dll, native uGUI)",
        "tags": [
          "Adventure",
          "Story",
          "Unity",
          "Mono",
          "x86",
          "Epic Games",
          "BepInEx",
          "Vietnamese"
        ],
        "description": "In-game uGUI trainer overlay (F11/Insert, VI/EN via F12) for Beacon Pines (Epic Games Store, Unity 2021.3.6f1 Mono x86). Zero original game files modified; includes God Mode / Hazard Shield, Unlock All 32 Charms, Unlimited Jump, Infinite Charms, 2x/3x/1.5x Move Speed, Items & Map ESP, Instant Fishing, Camera Zoom Out, Chronicle Unlock, Fast Dialogue, and Quick Utilities. Coexists cleanly with the 100% Vietnamese pack.",
        "description_vi": "Menu trainer uGUI ngay trong game (F11/Insert, đổi VI/EN bằng F12) cho Beacon Pines (Epic Games Store, Unity 2021.3.6f1 Mono x86). Không sửa bất kỳ tệp gốc nào của game; tích hợp Bất tử / Chống điện giật, Mở khóa 32 Bùa, Nhảy không giới hạn, Bùa vô hạn, Tăng tốc độ 2x/3x/1.5x, ESP vật phẩm & bản đồ, Câu cá tức thì, Thu phóng góc nhìn, Mở Biên Niên Sử, Tua nhanh thoại và Tiện ích nhanh. Chạy song song mượt mà với gói Việt hóa 100%.",
        "downloadUrl": "https://github.com/drak905/Drake-Trainer/raw/main/packages/BeaconPines-Trainer-v1.zip",
        "repoFolder": "trainers/55.Beacon-Pines",
        "hasTranslation": true,
        "translationName": "BeaconPines-Vietnamese-v1",
        "features": [
          "God Mode / Hazard Shield (F1)",
          "Unlock All 32 Charms (F2)",
          "Unlimited Jump (F3)",
          "Infinite Charms & All Choices (F4)",
          "Move Speed 2x/3x/1.5x (F5)",
          "Show All Items & Map ESP (F6)",
          "Instant Fishing (F7)",
          "Camera Zoom Out (F8)",
          "Unlock & Open Chronicle (F9)",
          "Fast Dialogue 10x (F10)",
          "Hide/Show uGUI Menu (F11 / Insert)",
          "Menu Language VI/EN (F12)"
        ],
        "features_vi": [
          "Bất tử / Chống điện giật (F1)",
          "Mở khóa toàn bộ 32 Bùa (F2)",
          "Nhảy không giới hạn (F3)",
          "Bùa vô hạn & Mọi lựa chọn (F4)",
          "Tăng tốc độ di chuyển 2x/3x/1.5x (F5)",
          "ESP Vật phẩm & Bản đồ (F6)",
          "Câu cá tức thì (F7)",
          "Thu phóng góc nhìn bản đồ (F8)",
          "Mở khóa & Mở Biên Niên Sử (F9)",
          "Tua nhanh hội thoại 10x (F10)",
          "Ẩn/Hiện menu uGUI (F11 / Insert)",
          "Ngôn ngữ menu VI/EN (F12)"
        ],
        "hotkeys": [
          {
            "key": "F1",
            "effect": "God Mode / Hazard Shield (ON by default): blocks ElectricFence and Electricutable shocks.",
            "effect_vi": "Bất tử / Chống điện giật (mặc định BẬT): chặn hàng rào điện và hiệu ứng bị giật."
          },
          {
            "key": "F2",
            "effect": "Unlock All Charms (+32): calls ManyWorlds.AddCard() for every official Charm so UI and saves sync cleanly.",
            "effect_vi": "Mở khóa toàn bộ Bùa (+32): gọi hàm gốc ManyWorlds.AddCard() để đồng bộ UI và bản lưu."
          },
          {
            "key": "F3",
            "effect": "Unlimited Jump (Space): removes jump cooldown and lets Luka hop endlessly during free roam.",
            "effect_vi": "Nhảy không giới hạn (Space): bỏ hồi chiêu nhảy, nhảy liên tục khi di chuyển tự do."
          },
          {
            "key": "F4",
            "effect": "Infinite Charms & All Choices: keeps all Charms and returns true for HasCard (preserving AddCard popups).",
            "effect_vi": "Bùa vô hạn & Mọi lựa chọn: giữ nguyên toàn bộ Bùa và luôn thỏa điều kiện HasCard (giữ hiệu ứng nhặt Bùa mới)."
          },
          {
            "key": "F5",
            "effect": "Move Speed Multiplier: cycles 2.0x -> 3.0x -> 1.5x -> OFF (1.0x) via Character.get_defaultVelocity().",
            "effect_vi": "Tăng tốc độ di chuyển: xoay vòng 2.0x -> 3.0x -> 1.5x -> TẮT (1.0x) qua Character.get_defaultVelocity()."
          },
          {
            "key": "F6",
            "effect": "Show All Items & Map ESP: world-to-screen labels for StoryTriggers, NavigationTriggers, Carriables, ElectricFences, and NPCs.",
            "effect_vi": "ESP Vật phẩm & Bản đồ: hiện nhãn vị trí mọi điểm sự kiện, cổng chuyển cảnh, vật phẩm cầm nắm, bẫy điện và NPC."
          },
          {
            "key": "F7",
            "effect": "Instant Fishing: instant bite (timeTillBite=0) and zero line snap tension (reelAmount=0).",
            "effect_vi": "Câu cá tức thì: cá cắn ngay (timeTillBite=0) và không bao giờ đứt dây (reelAmount=0)."
          },
          {
            "key": "F8",
            "effect": "Camera Zoom Out: cycles 1.35x -> 1.75x -> 1.00x orthographic view.",
            "effect_vi": "Thu phóng góc nhìn bản đồ: xoay vòng 1.35x -> 1.75x -> 1.00x."
          },
          {
            "key": "F9",
            "effect": "Unlock & Open Chronicle: enables HUD Chronicle and Charm Bag icons anywhere.",
            "effect_vi": "Mở khóa & Mở Biên Niên Sử: bật nút Biên Niên Sử và Túi Bùa ở mọi lúc."
          },
          {
            "key": "F10",
            "effect": "Fast Dialogue (10x): boosts TextAnimator speed for quick replays.",
            "effect_vi": "Tua nhanh hội thoại (10x): tăng tốc chạy chữ để chơi lại nhánh nhanh."
          },
          {
            "key": "F11 / Insert",
            "effect": "Hide / Show the draggable uGUI trainer menu.",
            "effect_vi": "Ẩn / Hiện bảng menu trainer (kéo thanh tiêu đề để di chuyển)."
          },
          {
            "key": "F12",
            "effect": "Switch menu language between Tiếng Việt and English.",
            "effect_vi": "Đổi ngôn ngữ menu giữa Tiếng Việt và English."
          }
        ],
        "install": [
          "Close Beacon Pines and unzip BeaconPines-Trainer-v1.zip anywhere.",
          "Double-click Install.bat (auto-detects Epic Games install or drag the game folder onto it).",
          "Start Beacon Pines via Epic Games Launcher. Press F11 / Insert to toggle the menu."
        ],
        "install_vi": [
          "Đóng Beacon Pines và giải nén BeaconPines-Trainer-v1.zip vào bất kỳ đâu.",
          "Nhấp đúp Install.bat (tự tìm thư mục Epic Games hoặc kéo thả thư mục game vào).",
          "Mở game qua Epic Games Launcher. Nhấn F11 / Insert để ẩn/hiện menu."
        ],
        "uninstall": "Close the game and double-click Uninstall.bat. Removes trainer files and removes the shared BepInEx x86 core only when no other plugin remains.",
        "uninstall_vi": "Đóng game và nhấp đúp Uninstall.bat. Xóa trainer và chỉ gỡ lõi BepInEx x86 dùng chung khi không còn plugin nào khác.",
        "warnings": [
          "Offline single-player only. Built for the Epic Games Store Unity 2021.3.6f1 Mono x86 build (verified by SHA-256).",
          "Beacon Pines has no RPG HP bar or currency wallet — Charms are its core resource (F2 / F4) and ElectricFence is its hazard (F1)."
        ],
        "warnings_vi": [
          "Chỉ dùng chơi đơn offline cho bản Epic Games Store Unity 2021.3.6f1 Mono x86 (đã kiểm tra SHA-256).",
          "Beacon Pines không có thanh máu RPG hay tiền tệ — Bùa (Charms) là tài nguyên chính (F2 / F4) và hàng rào điện là mối nguy hiểm vật lý (F1)."
        ],
        "verification": "Verified live in Beacon Pines.exe (PASS_READY_FOR_HUMAN, 15/15 Harmony hooks OK, 32 Charms cataloged, ScreenSpaceOverlay verified via PrintWindow 1388x824, ManyWorlds.HasCard delta OK, original EXE & DLL SHA-256 untouched).",
        "verification_vi": "Đã kiểm định trực tiếp trong Beacon Pines.exe (PASS_READY_FOR_HUMAN, đạt 15/15 hook Harmony, đủ 32 Bùa, xác nhận ScreenSpaceOverlay qua ảnh chụp 1388x824, delta ManyWorlds.HasCard OK, nguyên vẹn SHA-256 tệp gốc).",
        "pack": {
          "version": "v1.0.0",
          "url": "https://github.com/drak905/Drake-Trainer/raw/main/packages/BeaconPines-Vietnamese-v1.zip",
          "summary": "Full-game Vietnamese localization (7,103 / 7,103 unique story lines + 33 Charms + 78 UI terms — 100%, 0 tag/variable/slot errors) injected at runtime via BepInEx 5 x86 + HarmonyX with 15/15 matched dynamic SDFAA fonts built from the game's native TTFs (unified weight across menus, bubbles, book & UI; 0/74 missing Vietnamese diacritics). Zero original files modified; coexists with the trainer.",
          "summary_vi": "Bản Việt hóa 100% toàn bộ trò chơi (7.103 / 7.103 câu thoại/trang sách + 33 Bùa + 78 mục UI, 0 lỗi thẻ/biến/slot) nạp trực tiếp lúc chạy qua BepInEx 5 x86 + HarmonyX với 15/15 ánh xạ font động SDFAA đồng nhất nét từ TTF gốc của game (hết chữ đậm chữ nhạt ở bong bóng thoại & menu; đủ 74/74 dấu tiếng Việt). Không sửa tệp gốc; chạy song song với Trainer."
        }
      }
    ]/* FALLBACK-DATA-END */;
  }

  // Start app
  document.addEventListener('DOMContentLoaded', init);
})();
