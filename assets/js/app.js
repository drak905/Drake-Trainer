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
      meta_desc: 'Bộ sưu tập lưu giữ trainer game tùy chỉnh, DLL proxy gốc, plugin BepInEx Harmony, overlay ImGui và bản vá di động cho 35 game của Drake.',
      nav_trainers: 'Trainer',
      nav_translations: 'Bản Việt hóa',
      nav_arch: 'Kiến trúc',
      nav_downloads: 'Tải xuống',
      hero_pill: '100% độc lập • Không cần công cụ ngoài • Hai cách cài chỉ với một cú nhấp',
      hero_title: 'Trainer game hiệu năng cao<br><span class="gradient-text">Chế tác đến từng chi tiết</span>',
      hero_sub: 'Lưu giữ <span id="hero-count">35</span> trainer tùy chỉnh trong game, DLL proxy gốc, plugin BepInEx Harmony và bản vá bytecode. Mọi bản phát hành đều di động, không phá hủy dữ liệu và kèm mã nguồn đầy đủ để tự biên dịch lại.',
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
      trans_desc: '<span id="trans-count-desc">20</span> bản vá Việt hóa hoàn chỉnh được xây dựng song song với bộ công cụ dịch ngược',
      badge_custom_cpp: 'C++ tùy chỉnh',
      dl_vi: 'Tải bản Việt hóa (.zip) →',
      tr_afterimage: 'Hook rich-text động chống nhấp nháy ngôn ngữ, giao diện đa ngôn ngữ và dịch đầy đủ chuỗi nhiệm vụ.',
      tr_astral: 'Thay file văn bản của game bằng bản dịch tiếng Việt cho toàn bộ 13.808 mục: hội thoại, phép thuật, đặc quyền, menu và hướng dẫn. Có thể gỡ hoàn toàn.',
      tr_bo: 'Công cụ chèn font TextMeshPro có dấu tiếng Việt và từ điển chuỗi hội thoại.',
      tr_cristales: 'Plugin BepInEx 5 + HarmonyX dịch đầy đủ 13.000 chuỗi Articy (9.951 câu tiếng Anh gốc) cùng toàn bộ 5 phụ đề phim SRT sang Tiếng Việt, tự dựng 4 font Noto Sans SDF 229 ký tự lúc chạy, bật mặc định khi vào game và nhấn F10 để chuyển nhanh Tiếng Việt ↔ English. Không sửa file game gốc và chạy song song cùng Trainer.',
      tr_deadcells: 'Chèn tài nguyên vào file PAK cùng bộ glyph bitmap font tiếng Việt tùy chỉnh.',
      tr_dg: 'Thêm Tiếng Việt vào danh sách ngôn ngữ của chính game: dịch toàn bộ 5.302 đoạn văn bản, kèm font tiếng Việt. Giọng nói và chữ vẽ trong hình ảnh vẫn là tiếng Anh.',
      tr_ghostsong: 'Font dự phòng sub-mesh của Unity TextMeshPro với bộ ký tự Latin mở rộng tùy chỉnh.',
      tr_guac: 'Thay atlas bitmap font và thay thế từ điển văn bản trong bộ nhớ.',
      tr_knightica: 'Plugin BepInEx thêm Tiếng Việt vào danh sách ngôn ngữ của chính game: dịch đủ 1.816 chuỗi (giao diện, Chỉ Huy, Binh Chủng, Vật Phẩm, Phép Thuật, Thế Giới & Bách Khoa) kèm bộ font Noto Sans SDF 134 ký tự. Không sửa file game nào.',
      tr_motd: 'Gói Việt hóa thay thẻ ngôn ngữ tiếng Anh của game bằng bản dịch Việt: toàn bộ 3.221 chuỗi (giao diện, hội thoại, nhật ký, nhiệm vụ, vật phẩm), kèm font Cardo bổ sung 64 chữ cái tiếng Việt. Không cần UE4SS, không sửa file game nào.',
      tr_9years: 'Công cụ thay font BepInEx và bản dịch hội thoại cốt truyện hoàn chỉnh.',
      tr_roguelegacy: 'Plugin AppDomainManager + HarmonyX thêm Tiếng Việt vào Tùy chọn: dịch đủ 1.619 chuỗi LocStrings kèm 4 bộ font FNA Noto Sans dựng lúc chạy. Không sửa file game nào.',
      tr_voidwrought: 'Bộ chặn bảng bản địa hóa BepInEx và bộ nạp atlas font tiếng Việt.',
      tr_wol: 'Plugin BepInEx thêm tiếng Việt vào danh sách ngôn ngữ: 1.948 đoạn văn bản riêng biệt (menu, phép thuật, di vật, trang phục, hội thoại). Không sửa file game nào.',
      tr_wbdt: 'Gói Việt hóa thay tệp ngôn ngữ Thụy Điển của game bằng bản dịch Việt: 514 chuỗi (menu, hội thoại, vật phẩm, mật khẩu), kèm hai font Dragon Viet Sans có đủ dấu tiếng Việt. Chọn tiếng việt trong Tùy chọn → Ngôn ngữ. Không sửa wb.exe.',
      tr_neon: 'Gói Việt hóa thêm mục TIẾNG VIỆT vào menu ngôn ngữ của game: 2.631 mục dịch (menu, hội thoại, vật phẩm, mô tả), dùng một font Việt tạo lúc game chạy từ LiberationSans có sẵn trong game. Chọn TIẾNG VIỆT trong Options → Language. Không sửa file game; dùng chung lõi BepInEx với trainer nên cài riêng hoặc cài cả hai đều được. Hãy mở game bằng Epic Games Launcher.',
      tr_etg: 'Gói Việt hóa thêm mục TIẾNG VIỆT vào Options → Gameplay → Language: 5.920 đoạn dịch (menu, vật phẩm, kẻ địch, synergy, hội thoại), dùng một font Noto Sans dựng sẵn thành ảnh bitmap. Không cần mở app Epic để chạy game. Không sửa file game; dùng chung lõi BepInEx với trainer nên cài riêng hoặc cài cả hai đều được.',
      tr_20xx: 'Gói Việt hóa thay ngôn ngữ Ý của game bằng tiếng Việt: 1.894 ô dịch trong 10 file dữ liệu, cùng 47 bảng font được thêm 100 ký tự có dấu. Chọn Tiếng Việt trong Settings > Language (sau Português). Có sao lưu và Uninstall.bat khôi phục theo mã băm; Epic Verify cũng trả lại tiếng Ý. Chưa xem trong game: chữ nhặt đồ, cửa hàng, giới thiệu boss. Dùng chung được với trainer.',
      tr_nuh: 'Gói Việt hóa thêm TIẾNG VIỆT làm ngôn ngữ thứ 12 của game: 1.436 mục chữ được dịch, một họ font Exo 2 (giấy phép OFL) cho cả hai hệ chữ của game. Vào Options > LANGUAGE ở màn hình tiêu đề và chọn TIẾNG VIỆT. Không sửa file game nào; trình cài kiểm tra mã băm bản 1.0.5; Uninstall.bat đưa ngôn ngữ đã lưu về English. Dùng chung lõi BepInEx với trainer. Đã xem: tiêu đề, Options, hội thoại hướng dẫn, HUD, menu tạm dừng. Chưa xem: thẻ lên cấp, màn kết thúc, cửa hàng. Bản dịch có hỗ trợ máy, chưa có người Việt bản ngữ đọc lại.',
      tr_crashlands: 'Gói Việt hóa đặt tiếng Việt vào chỗ của tiếng Trung (zh-CN) trong game: khoảng 8.830 đoạn chữ (86.000 từ: menu, vật phẩm, sinh vật, nhiệm vụ và toàn bộ hội thoại cốt truyện) trong 5 tệp json. Không sửa Crashlands.exe và data.win; khi đã cài, tiếng Trung sẽ không còn. Trong game vào Settings > Interface > Language rồi bấm mũi tên phải một lần để tới Tiếng Việt. Đã xem trực tiếp (trên bản sao): menu chính, cài đặt, màn chọn chế độ và độ khó, phụ đề mở đầu, khoảng 40 câu hội thoại đầu game, menu tạm dừng, bảng nhân vật, nhiệm vụ và bản đồ. Chưa xem: mô tả vật phẩm và sinh vật, chế tạo, cửa hàng, boss, nhiệm vụ về sau, chế độ sandbox và creative. Bản dịch có hỗ trợ máy, chưa có người Việt bản ngữ đọc lại. Dùng chung được với trainer.',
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
      footer_desc: 'Bộ lưu giữ trainer game tuyển chọn • Mã nguồn mở (MIT)',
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
      tag_vi_labels: {
        'Has Translation': 'Có bản dịch', 'Turn-Based': 'Theo lượt', 'Adventure': 'Phiêu lưu',
        'Puzzle': 'Giải đố', 'Atmospheric': 'Đậm không khí', 'Surreal': 'Siêu thực',
        'Mythology': 'Thần thoại', 'Musical': 'Âm nhạc', 'Cosmic Horror': 'Kinh dị vũ trụ',
        'Dungeon Crawler': 'Khám phá hầm ngục', 'Racing-Combat': 'Đua xe chiến đấu',
        'Stealth-Action': 'Hành động lén lút', 'Action-Adventure': 'Hành động phiêu lưu',
        'Spellcasting': 'Phép thuật', 'Deckbuilder': 'Xây bộ bài', 'Action': 'Hành động',
        'Platformer': 'Đi cảnh', 'Run-and-Gun': 'Vừa chạy vừa bắn', 'Retro': 'Hoài cổ',
        'Dungeon': 'Hầm ngục', 'Roguelike': 'Roguelike', 'Souls-like': 'Souls-like', 'Auto-Battler': 'Tự động chiến đấu', 'Strategy': 'Chiến thuật', 'In-Game Menu': 'Menu trong game',
        'JRPG': 'Nhập vai Nhật Bản', 'Time Travel': 'Du hành thời gian'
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
          "In-Game HUD Menu (Home)",
          "God Mode (Survives Traps & Spikes)",
          "Add +100 to All Bag Items (F2)",
          "Unlimited Air Jumps (F3)",
          "Unlimited Weapon Skills / MP (F4)",
          "2x Movement Speed (F5)",
          "Interactive Minimap Item Radar (PgUp)"
        ],
        "features_vi": [
          "Menu HUD trong game (Home)",
          "Bất tử (sống sót qua bẫy và gai)",
          "Cộng +100 cho mọi vật phẩm trong túi (F2)",
          "Nhảy trên không không giới hạn (F3)",
          "Kỹ năng vũ khí / MP vô hạn (F4)",
          "Tốc độ di chuyển x2 (F5)",
          "Radar vật phẩm trên bản đồ thu nhỏ (PgUp)"
        ],
        "hotkeys": [
          {
            "key": "Home",
            "effect": "Toggle In-Game Trainer HUD",
            "effect_vi": "Bật/tắt HUD trainer trong game"
          },
          {
            "key": "F1",
            "effect": "God Mode (Invincible against hazards, traps, bosses)",
            "effect_vi": "Bất tử (miễn nhiễm vật cản nguy hiểm, bẫy và trùm)"
          },
          {
            "key": "F2",
            "effect": "Add +100 of every item in inventory bag (up to 999)",
            "effect_vi": "Cộng +100 cho mọi vật phẩm trong túi đồ (tối đa 999)"
          },
          {
            "key": "F3",
            "effect": "Unlimited Air Jumps",
            "effect_vi": "Nhảy trên không không giới hạn"
          },
          {
            "key": "F4",
            "effect": "Infinite Weapon Skills & MP",
            "effect_vi": "Kỹ năng vũ khí và MP vô hạn"
          },
          {
            "key": "F5",
            "effect": "2x Character Movement Speed",
            "effect_vi": "Tốc độ di chuyển nhân vật x2"
          },
          {
            "key": "PgUp",
            "effect": "Map Item Markers (shows chests, pickups, NPCs on minimap)",
            "effect_vi": "Đánh dấu vật phẩm trên bản đồ (hiện rương, vật phẩm nhặt và NPC trên bản đồ thu nhỏ)"
          }
        ]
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
          "In-Game Debug/Cheat Menu (F1 / [ ])",
          "God Mode (Infinite HP & Mana)",
          "Unlimited Air Jumps",
          "One-Hit Kill",
          "Currency Modifiers (Quartz, Sun, Stars)"
        ],
        "features_vi": [
          "Menu Debug/Cheat trong game (F1 / [ ])",
          "Bất tử (HP và Mana vô hạn)",
          "Nhảy trên không không giới hạn",
          "Hạ gục chỉ với một đòn",
          "Chỉnh tiền tệ (Quartz, Sun, Stars)"
        ],
        "hotkeys": [
          {
            "key": "F1 or [ / ]",
            "effect": "Open In-Game Developer Debug/Cheat Menu",
            "effect_vi": "Mở menu Debug/Cheat của nhà phát triển trong game"
          },
          {
            "key": "1",
            "effect": "Infinite HP",
            "effect_vi": "HP vô hạn"
          },
          {
            "key": "2",
            "effect": "Auto Kill Enemies (One-Hit Kill)",
            "effect_vi": "Tự động hạ gục kẻ địch (một đòn)"
          },
          {
            "key": "3",
            "effect": "Infinite Mana Lock",
            "effect_vi": "Khóa Mana vô hạn"
          },
          {
            "key": "4",
            "effect": "Add 9,999 Quartz & Sun Crystals",
            "effect_vi": "Cộng 9.999 Quartz và Sun Crystal"
          }
        ],
        "translationName": "Vietnamese v1.0.0"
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
          "God Mode (Hazard/Spike/Freeze Immune)",
          "Unlimited Air Jump & Daruma Reset",
          "One-Hit Kill (Tengu Duo Safe)",
          "Infinite Tea / Kettle Healing",
          "Add Fox Fire Currency",
          "Kodama & Collectible Map Overlay (F2)"
        ],
        "features_vi": [
          "Bất tử (miễn nhiễm nguy hiểm/gai/đóng băng)",
          "Nhảy trên không không giới hạn và hồi Daruma",
          "Hạ gục một đòn (an toàn với Tengu Duo)",
          "Hồi máu bằng trà / ấm trà vô hạn",
          "Cộng tiền Fox Fire",
          "Lớp phủ bản đồ Kodama và vật phẩm thu thập (F2)"
        ],
        "hotkeys": [
          {
            "key": "F1",
            "effect": "God Mode (Immune to damage, spikes, falls, ice)",
            "effect_vi": "Bất tử (miễn nhiễm sát thương, gai, rơi, băng)"
          },
          {
            "key": "F2",
            "effect": "Toggle Kodama & Collectible Map Overlay",
            "effect_vi": "Bật/tắt lớp phủ bản đồ Kodama và vật phẩm thu thập"
          },
          {
            "key": "F3",
            "effect": "Add +5,000 Fox Fire Currency",
            "effect_vi": "Cộng +5.000 tiền Fox Fire"
          },
          {
            "key": "F4",
            "effect": "Unlimited Jump / Infinite Daruma Reset",
            "effect_vi": "Nhảy không giới hạn / hồi Daruma vô hạn"
          },
          {
            "key": "F5",
            "effect": "One-Hit Kill (Boss-safe)",
            "effect_vi": "Hạ gục một đòn (an toàn với trùm)"
          },
          {
            "key": "F6",
            "effect": "Infinite Tea Kettle Healing",
            "effect_vi": "Hồi máu bằng ấm trà vô hạn"
          }
        ]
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
          "God Mode / Invincibility",
          "Unlimited Energy",
          "Instant Weapon Charge",
          "One-Hit Core Overload",
          "Add Energy & Orbs",
          "Configurable INI Hotkeys"
        ],
        "features_vi": [
          "Bất tử / Vô địch",
          "Năng lượng vô hạn",
          "Nạp vũ khí tức thì",
          "Quá tải lõi chỉ với một đòn",
          "Cộng năng lượng và quả cầu",
          "Phím tắt cấu hình qua file INI"
        ],
        "hotkeys": [
          {
            "key": "F1",
            "effect": "God Mode (No damage from lasers or environmental turrets)",
            "effect_vi": "Bất tử (không bị tia laser hay súng tháp trong môi trường gây sát thương)"
          },
          {
            "key": "F2",
            "effect": "Unlimited Energy Lock",
            "effect_vi": "Khóa năng lượng vô hạn"
          },
          {
            "key": "F3",
            "effect": "Instant Max Weapon Charge",
            "effect_vi": "Nạp đầy vũ khí tức thì"
          },
          {
            "key": "F4",
            "effect": "One-Hit Core Overload",
            "effect_vi": "Quá tải lõi chỉ với một đòn"
          },
          {
            "key": "F5",
            "effect": "Add 50,000 Power Energy",
            "effect_vi": "Cộng 50.000 năng lượng"
          }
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
          "God Mode (No-Damage Lock)",
          "Infinite Gold & Cells",
          "Unlimited Jumps",
          "One-Hit Kill",
          "Instant Skill & Mutation Cooldowns"
        ],
        "features_vi": [
          "Bất tử (khóa không nhận sát thương)",
          "Vàng và Cells vô hạn",
          "Nhảy không giới hạn",
          "Hạ gục một đòn",
          "Hồi chiêu kỹ năng và đột biến tức thì"
        ],
        "hotkeys": [
          {
            "key": "F1",
            "effect": "Toggle God Mode",
            "effect_vi": "Bật/tắt Bất tử"
          },
          {
            "key": "F2",
            "effect": "Infinite Gold (+100,000)",
            "effect_vi": "Vàng vô hạn (+100.000)"
          },
          {
            "key": "F3",
            "effect": "Infinite Cells (+1,000)",
            "effect_vi": "Cells vô hạn (+1.000)"
          },
          {
            "key": "F4",
            "effect": "Unlimited Air Jumps",
            "effect_vi": "Nhảy trên không không giới hạn"
          },
          {
            "key": "F5",
            "effect": "One-Hit Kill",
            "effect_vi": "Hạ gục một đòn"
          }
        ]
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
        "translationName": "Vietnamese v1.0.0"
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
          "In-Game Dear ImGui Menu (Insert / F10)",
          "God Mode",
          "Infinite Nanites & Consumables",
          "Unlimited Air Jumps",
          "2x Move Speed",
          "One-Hit Kill",
          "Infinite Stamina & Spirit",
          "Full Map & Icon Reveal"
        ],
        "features_vi": [
          "Menu Dear ImGui trong game (Insert / F10)",
          "Bất tử",
          "Nanite và vật tiêu hao vô hạn",
          "Nhảy trên không không giới hạn",
          "Tốc độ di chuyển x2",
          "Hạ gục một đòn",
          "Thể lực và Tinh thần vô hạn",
          "Hiện toàn bộ bản đồ và biểu tượng"
        ],
        "hotkeys": [
          {
            "key": "Insert or F10",
            "effect": "Toggle In-Game Dear ImGui Overlay Menu",
            "effect_vi": "Bật/tắt menu overlay Dear ImGui trong game"
          },
          {
            "key": "F1",
            "effect": "God Mode (No damage, cannot die)",
            "effect_vi": "Bất tử (không nhận sát thương, không thể chết)"
          },
          {
            "key": "F2",
            "effect": "Add Nanites (+10,000)",
            "effect_vi": "Cộng Nanite (+10.000)"
          },
          {
            "key": "F3",
            "effect": "Infinite Nanites & Consumables Lock",
            "effect_vi": "Khóa Nanite và vật tiêu hao vô hạn"
          },
          {
            "key": "F4",
            "effect": "Unlimited Air Jumps",
            "effect_vi": "Nhảy trên không không giới hạn"
          },
          {
            "key": "F5",
            "effect": "2x Movement Speed",
            "effect_vi": "Tốc độ di chuyển x2"
          },
          {
            "key": "F6",
            "effect": "One-Hit Kill",
            "effect_vi": "Hạ gục một đòn"
          },
          {
            "key": "F8",
            "effect": "Infinite Stamina & Spirit",
            "effect_vi": "Thể lực và Tinh thần vô hạn"
          },
          {
            "key": "F9",
            "effect": "Reveal Entire Map with All Items & Save Stations",
            "effect_vi": "Hiện toàn bộ bản đồ cùng mọi vật phẩm và điểm lưu"
          }
        ]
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
          "God Mode / Invincible Luchador",
          "Infinite Stamina",
          "Unlimited Special Moves",
          "Unlimited Air Jumps",
          "Add Silver / Coins",
          "One-Hit Kill"
        ],
        "features_vi": [
          "Bất tử / Luchador vô địch",
          "Thể lực vô hạn",
          "Chiêu đặc biệt không giới hạn",
          "Nhảy trên không không giới hạn",
          "Cộng bạc / xu",
          "Hạ gục một đòn"
        ],
        "hotkeys": [
          {
            "key": "F1",
            "effect": "God Mode",
            "effect_vi": "Bất tử"
          },
          {
            "key": "F2",
            "effect": "Add Coins (+10,000)",
            "effect_vi": "Cộng xu (+10.000)"
          },
          {
            "key": "F3",
            "effect": "Infinite Stamina & Special Moves",
            "effect_vi": "Thể lực và chiêu đặc biệt vô hạn"
          },
          {
            "key": "F4",
            "effect": "Unlimited Air Jumps",
            "effect_vi": "Nhảy trên không không giới hạn"
          },
          {
            "key": "F5",
            "effect": "One-Hit Kill",
            "effect_vi": "Hạ gục một đòn"
          }
        ]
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
          "Native Pixel HUD & Toasts",
          "God Mode (F1)",
          "Add Money (F2)",
          "Unlimited Money & Items (F3)",
          "Unlimited Jump (F4)",
          "2x Speed (F5)",
          "Full Level Radar / ESP (F6)",
          "One-Hit Kill (F7)",
          "Weapon Cycle (F8)",
          "Windows 11 Fullscreen Crash Fix"
        ],
        "features_vi": [
          "HUD pixel và thông báo gốc",
          "Bất tử (F1)",
          "Cộng tiền (F2)",
          "Tiền và vật phẩm vô hạn (F3)",
          "Nhảy không giới hạn (F4)",
          "Tốc độ x2 (F5)",
          "Radar / ESP toàn màn (F6)",
          "Hạ gục một đòn (F7)",
          "Đổi vũ khí (F8)",
          "Sửa lỗi crash toàn màn hình trên Windows 11"
        ],
        "hotkeys": [
          {
            "key": "F1",
            "effect": "God Mode",
            "effect_vi": "Bất tử"
          },
          {
            "key": "F2",
            "effect": "Add Money (+500)",
            "effect_vi": "Cộng tiền (+500)"
          },
          {
            "key": "F3",
            "effect": "Unlimited Money & Ammo Lock",
            "effect_vi": "Khóa tiền và đạn vô hạn"
          },
          {
            "key": "F4",
            "effect": "Unlimited Jump",
            "effect_vi": "Nhảy không giới hạn"
          },
          {
            "key": "F5",
            "effect": "2x Movement Speed",
            "effect_vi": "Tốc độ di chuyển x2"
          },
          {
            "key": "F6",
            "effect": "Full-Level Radar Bar & Objective ESP",
            "effect_vi": "Thanh radar toàn màn và ESP mục tiêu"
          },
          {
            "key": "F7",
            "effect": "One-Hit Kill",
            "effect_vi": "Hạ gục một đòn"
          },
          {
            "key": "F8",
            "effect": "Cycle Next Weapon",
            "effect_vi": "Đổi sang vũ khí kế tiếp"
          }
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
          "In-Game Pixel HUD",
          "God Mode (F1)",
          "Add Coins (F2)",
          "Unlimited Money & Ammo (F3)",
          "Unlimited Jump (F4)",
          "2x Speed (F5)",
          "Map Radar / Objective ESP (F6)",
          "One-Hit Kill (F7)",
          "Weapon Cycle (F8)"
        ],
        "features_vi": [
          "HUD pixel trong game",
          "Bất tử (F1)",
          "Cộng xu (F2)",
          "Tiền và đạn vô hạn (F3)",
          "Nhảy không giới hạn (F4)",
          "Tốc độ x2 (F5)",
          "Radar bản đồ / ESP mục tiêu (F6)",
          "Hạ gục một đòn (F7)",
          "Đổi vũ khí (F8)"
        ],
        "hotkeys": [
          {
            "key": "F1",
            "effect": "God Mode",
            "effect_vi": "Bất tử"
          },
          {
            "key": "F2",
            "effect": "Add Coins (+500)",
            "effect_vi": "Cộng xu (+500)"
          },
          {
            "key": "F3",
            "effect": "Unlimited Coins & Ammo Lock",
            "effect_vi": "Khóa xu và đạn vô hạn"
          },
          {
            "key": "F4",
            "effect": "Unlimited Air Jump",
            "effect_vi": "Nhảy trên không không giới hạn"
          },
          {
            "key": "F5",
            "effect": "2x Movement Speed",
            "effect_vi": "Tốc độ di chuyển x2"
          },
          {
            "key": "F6",
            "effect": "Map Radar / Objective ESP",
            "effect_vi": "Radar bản đồ / ESP mục tiêu"
          },
          {
            "key": "F7",
            "effect": "One-Hit Kill",
            "effect_vi": "Hạ gục một đòn"
          },
          {
            "key": "F8",
            "effect": "Cycle Weapon",
            "effect_vi": "Đổi vũ khí"
          }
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
          "Retro HUD & Menus",
          "God Mode (F1)",
          "Add Money (F2)",
          "Unlimited Items & Ammo (F3)",
          "Unlimited Jump (F4)",
          "2x Speed (F5)",
          "Full Level Map ESP (F6)",
          "One-Hit Kill (F7)",
          "Weapon Cycle (F8)"
        ],
        "features_vi": [
          "HUD và menu phong cách retro",
          "Bất tử (F1)",
          "Cộng tiền (F2)",
          "Vật phẩm và đạn vô hạn (F3)",
          "Nhảy không giới hạn (F4)",
          "Tốc độ x2 (F5)",
          "ESP bản đồ toàn màn (F6)",
          "Hạ gục một đòn (F7)",
          "Đổi vũ khí (F8)"
        ],
        "hotkeys": [
          {
            "key": "F1",
            "effect": "God Mode",
            "effect_vi": "Bất tử"
          },
          {
            "key": "F2",
            "effect": "Add Money (+500)",
            "effect_vi": "Cộng tiền (+500)"
          },
          {
            "key": "F3",
            "effect": "Unlimited Money & Items Lock",
            "effect_vi": "Khóa tiền và vật phẩm vô hạn"
          },
          {
            "key": "F4",
            "effect": "Unlimited Jump",
            "effect_vi": "Nhảy không giới hạn"
          },
          {
            "key": "F5",
            "effect": "2x Movement Speed",
            "effect_vi": "Tốc độ di chuyển x2"
          },
          {
            "key": "F6",
            "effect": "Full Level Map ESP",
            "effect_vi": "ESP bản đồ toàn màn"
          },
          {
            "key": "F7",
            "effect": "One-Hit Kill",
            "effect_vi": "Hạ gục một đòn"
          },
          {
            "key": "F8",
            "effect": "Weapon Cycle",
            "effect_vi": "Đổi vũ khí"
          }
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
          "God Mode (Darkness/Hazard Immune)",
          "Infinite Armor & Shadow Gauge",
          "Unlimited Jumps",
          "Infinite Halberd Energy",
          "Add Light Crystals (+10k)",
          "One-Hit Kill"
        ],
        "features_vi": [
          "Bất tử (miễn nhiễm bóng tối/nguy hiểm)",
          "Giáp và thanh Bóng tối vô hạn",
          "Nhảy không giới hạn",
          "Năng lượng Halberd vô hạn",
          "Cộng Tinh thể ánh sáng (+10k)",
          "Hạ gục một đòn"
        ],
        "hotkeys": [
          {
            "key": "F1",
            "effect": "God Mode (Immune to all hazards and curses)",
            "effect_vi": "Bất tử (miễn nhiễm mọi nguy hiểm và lời nguyền)"
          },
          {
            "key": "F2",
            "effect": "Add Light Crystals (+10,000)",
            "effect_vi": "Cộng Tinh thể ánh sáng (+10.000)"
          },
          {
            "key": "F3",
            "effect": "Infinite Armor & Halberd Energy",
            "effect_vi": "Giáp và năng lượng Halberd vô hạn"
          },
          {
            "key": "F4",
            "effect": "Unlimited Air Jumps",
            "effect_vi": "Nhảy trên không không giới hạn"
          },
          {
            "key": "F5",
            "effect": "One-Hit Kill",
            "effect_vi": "Hạ gục một đòn"
          }
        ]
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
          "God Mode (Infinite Hearts)",
          "Infinite Stamina / Unlimited Roll",
          "Unlimited Sprint & Jump",
          "Add Bugs & Coins",
          "One-Hit Kill"
        ],
        "features_vi": [
          "Bất tử (tim vô hạn)",
          "Thể lực vô hạn / lăn không giới hạn",
          "Chạy nước rút và nhảy không giới hạn",
          "Cộng côn trùng và xu",
          "Hạ gục một đòn"
        ],
        "hotkeys": [
          {
            "key": "F1",
            "effect": "God Mode (Infinite Hearts)",
            "effect_vi": "Bất tử (tim vô hạn)"
          },
          {
            "key": "F2",
            "effect": "Add Bugs & Currency (+5,000)",
            "effect_vi": "Cộng côn trùng và tiền tệ (+5.000)"
          },
          {
            "key": "F3",
            "effect": "Infinite Stamina Lock",
            "effect_vi": "Khóa thể lực vô hạn"
          },
          {
            "key": "F4",
            "effect": "Unlimited Jump / Sprint",
            "effect_vi": "Nhảy / chạy nước rút không giới hạn"
          },
          {
            "key": "F5",
            "effect": "One-Hit Kill",
            "effect_vi": "Hạ gục một đòn"
          }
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
          "Infinite Money & Meta (F2)",
          "Special Move Cooldown Lock (F3)",
          "2x Character Move Distance (F4)",
          "2x Game Speed (F5)",
          "Infinite Consumable Potions (F6)",
          "No Tile Cooldown (F7)",
          "One-Hit Kill (F8)",
          "Reveal Full Sector Map (F9)"
        ],
        "features_vi": [
          "Bất tử (F1)",
          "Tiền và Meta vô hạn (F2)",
          "Khóa hồi chiêu chiêu đặc biệt (F3)",
          "Khoảng cách di chuyển nhân vật x2 (F4)",
          "Tốc độ game x2 (F5)",
          "Thuốc tiêu hao vô hạn (F6)",
          "Không hồi chiêu ô (F7)",
          "Hạ gục một đòn (F8)",
          "Hiện toàn bộ bản đồ khu vực (F9)"
        ],
        "hotkeys": [
          {
            "key": "F1",
            "effect": "God Mode",
            "effect_vi": "Bất tử"
          },
          {
            "key": "F2",
            "effect": "Infinite Coins & Meta Currency",
            "effect_vi": "Xu và tiền Meta vô hạn"
          },
          {
            "key": "F3",
            "effect": "Unlimited Special Move (Dash/Jump)",
            "effect_vi": "Chiêu đặc biệt không giới hạn (Lướt/Nhảy)"
          },
          {
            "key": "F4",
            "effect": "2x Character Move Distance",
            "effect_vi": "Khoảng cách di chuyển nhân vật x2"
          },
          {
            "key": "F5",
            "effect": "2x Game Speed",
            "effect_vi": "Tốc độ game x2"
          },
          {
            "key": "F6",
            "effect": "Infinite Consumable Potions",
            "effect_vi": "Thuốc tiêu hao vô hạn"
          },
          {
            "key": "F7",
            "effect": "No Tile Cooldown",
            "effect_vi": "Không hồi chiêu ô"
          },
          {
            "key": "F8",
            "effect": "One-Hit Kill",
            "effect_vi": "Hạ gục một đòn"
          },
          {
            "key": "F9",
            "effect": "Reveal Entire Sector Map",
            "effect_vi": "Hiện toàn bộ bản đồ khu vực"
          }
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
          "God Mode",
          "Infinite Void Souls / Currency",
          "Unlimited Air Jumps & Dash",
          "Infinite Healing / Ichor",
          "One-Hit Kill"
        ],
        "features_vi": [
          "Bất tử",
          "Linh hồn hư không / tiền tệ vô hạn",
          "Nhảy và lướt trên không không giới hạn",
          "Hồi máu / Ichor vô hạn",
          "Hạ gục một đòn"
        ],
        "hotkeys": [
          {
            "key": "F1",
            "effect": "God Mode",
            "effect_vi": "Bất tử"
          },
          {
            "key": "F2",
            "effect": "Add Void Souls (+10,000)",
            "effect_vi": "Cộng Linh hồn hư không (+10.000)"
          },
          {
            "key": "F3",
            "effect": "Infinite Ichor & Healing",
            "effect_vi": "Ichor và hồi máu vô hạn"
          },
          {
            "key": "F4",
            "effect": "Unlimited Air Jumps & Dash",
            "effect_vi": "Nhảy và lướt trên không không giới hạn"
          },
          {
            "key": "F5",
            "effect": "One-Hit Kill",
            "effect_vi": "Hạ gục một đòn"
          }
        ]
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
        "translationName": "Vietnamese v1.0.0"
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
        ]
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
        ]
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
        ]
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
        ]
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
        ]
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
        ]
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
          "Cheat Engine"
        ],
        "downloadUrl": "https://github.com/drak905/Drake-Trainer/raw/main/packages/ScourgeBringer-Trainer-v1.zip",
        "description": "Direct module pointer path [[ScourgeBringer.exe+1F57F98]+8] anchored to player object; zero scripts needed.",
        "description_vi": "Đường dẫn con trỏ module trực tiếp [[ScourgeBringer.exe+1F57F98]+8] neo vào đối tượng người chơi, không cần script.",
        "version": "v1.0.0",
        "hasTranslation": false,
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
        ]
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
        ]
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
        ]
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
        ]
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
        ]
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
        ]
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
        ]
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
        ]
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
        ]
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
        ]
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
        ]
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
        ]
      }
    ]/* FALLBACK-DATA-END */;
  }

  // Start app
  document.addEventListener('DOMContentLoaded', init);
})();
