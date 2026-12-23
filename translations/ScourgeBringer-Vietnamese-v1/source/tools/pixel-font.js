'use strict';
/*
 * Crisp Vietnamese bitmap pixel font for baked XNB atlases (common_2, common_3).
 * Zero anti-aliasing blur, zero vertical/horizontal clipping, 100% distinct diacritics.
 *
 * Variants:
 *  - '6x': 6px cap-height glyphs in an 11px line box (rows 0..10):
 *            rows 0..1: diacritics above (stacked circumflex/breve + tone fits cleanly!)
 *            row  2:    1px gap (horns sit at cap top-right)
 *            rows 3..8: 6px tall uppercase glyph body (vanilla-like bold-ish strokes)
 *            row  9:    1px gap
 *            row  10:   dot below (ụ, ặ, ạ, ị, ệ, ộ, ợ, ự, ...)
 *  - '6x-tight': narrower spacing / compact 4px-wide letters for tight boxes
 *                (quit 33px, realm-unknown 65px, realm-living-walls 126px, map 46px)
 *  - '5x': 5px cap-height glyphs in an 8px line box (rows 0..7) for press-any-button
 *          (no dot-below letters):
 *            rows 0..1: diacritics above
 *            row  2:    gap / cap top? Actually rows 0..1 accent, row 2 gap, rows 3..7 = 5px body!
 */

// 5x6 uppercase base glyphs (wide, bold aesthetic matching ScourgeBringer's common_2)
const BASE_5X6 = {
  'A': [
    '.###.',
    '#...#',
    '#...#',
    '#####',
    '#...#',
    '#...#',
  ],
  'B': [
    '####.',
    '#...#',
    '####.',
    '#...#',
    '#...#',
    '####.',
  ],
  'C': [
    '.####',
    '#....',
    '#....',
    '#....',
    '#....',
    '.####',
  ],
  'D': [
    '####.',
    '#...#',
    '#...#',
    '#...#',
    '#...#',
    '####.',
  ],
  'Đ': [
    '####.',
    '#...#',
    '###.#',
    '#...#',
    '#...#',
    '####.',
  ],
  'E': [
    '#####',
    '#....',
    '####.',
    '#....',
    '#....',
    '#####',
  ],
  'F': [
    '#####',
    '#....',
    '####.',
    '#....',
    '#....',
    '#....',
  ],
  'G': [
    '.####',
    '#....',
    '#..##',
    '#...#',
    '#...#',
    '.####',
  ],
  'H': [
    '#...#',
    '#...#',
    '#####',
    '#...#',
    '#...#',
    '#...#',
  ],
  'I': [
    '###',
    '.#.',
    '.#.',
    '.#.',
    '.#.',
    '###',
  ],
  'J': [
    '..###',
    '...#.',
    '...#.',
    '#..#.',
    '#..#.',
    '.##..',
  ],
  'K': [
    '#...#',
    '#..#.',
    '###..',
    '#..#.',
    '#...#',
    '#...#',
  ],
  'L': [
    '#....',
    '#....',
    '#....',
    '#....',
    '#....',
    '#####',
  ],
  'M': [
    '#...#',
    '##.##',
    '#.#.#',
    '#...#',
    '#...#',
    '#...#',
  ],
  'N': [
    '#...#',
    '##..#',
    '#.#.#',
    '#..##',
    '#...#',
    '#...#',
  ],
  'O': [
    '.###.',
    '#...#',
    '#...#',
    '#...#',
    '#...#',
    '.###.',
  ],
  'P': [
    '####.',
    '#...#',
    '####.',
    '#....',
    '#....',
    '#....',
  ],
  'Q': [
    '.###.',
    '#...#',
    '#...#',
    '#.#.#',
    '#..#.',
    '.##.#',
  ],
  'R': [
    '####.',
    '#...#',
    '####.',
    '#.#..',
    '#..#.',
    '#...#',
  ],
  'S': [
    '.####',
    '#....',
    '.###.',
    '....#',
    '....#',
    '####.',
  ],
  'T': [
    '#####',
    '..#..',
    '..#..',
    '..#..',
    '..#..',
    '..#..',
  ],
  'U': [
    '#...#',
    '#...#',
    '#...#',
    '#...#',
    '#...#',
    '.###.',
  ],
  'V': [
    '#...#',
    '#...#',
    '#...#',
    '.#.#.',
    '.#.#.',
    '..#..',
  ],
  'W': [
    '#...#',
    '#...#',
    '#...#',
    '#.#.#',
    '##.##',
    '#...#',
  ],
  'X': [
    '#...#',
    '.#.#.',
    '..#..',
    '.#.#.',
    '#...#',
    '#...#',
  ],
  'Y': [
    '#...#',
    '.#.#.',
    '..#..',
    '..#..',
    '..#..',
    '..#..',
  ],
  'Z': [
    '#####',
    '...#.',
    '..#..',
    '.#...',
    '#....',
    '#####',
  ],
  '.': [
    '..',
    '..',
    '..',
    '..',
    '..',
    '##',
  ],
  ' ': [
    '...',
    '...',
    '...',
    '...',
    '...',
    '...',
  ],
};

// Compact 4x6 uppercase glyphs for tight boxes (still razor-sharp!)
const BASE_4X6 = {
  'A': ['.##.', '#..#', '#..#', '####', '#..#', '#..#'],
  'B': ['###.', '#..#', '###.', '#..#', '#..#', '###.'],
  'C': ['.###', '#...', '#...', '#...', '#...', '.###'],
  'D': ['###.', '#..#', '#..#', '#..#', '#..#', '###.'],
  'Đ': ['###.', '#..#', '##.#', '#..#', '#..#', '###.'],
  'E': ['####', '#...', '###.', '#...', '#...', '####'],
  'G': ['.###', '#...', '#.##', '#..#', '#..#', '.###'],
  'H': ['#..#', '#..#', '####', '#..#', '#..#', '#..#'],
  'I': ['###', '.#.', '.#.', '.#.', '.#.', '###'],
  'K': ['#..#', '#.#.', '##..', '#.#.', '#..#', '#..#'],
  'L': ['#...', '#...', '#...', '#...', '#...', '####'],
  'M': ['#...#', '##.##', '#.#.#', '#...#', '#...#', '#...#'],
  'N': ['#..#', '##.#', '#.##', '#..#', '#..#', '#..#'],
  'O': ['.##.', '#..#', '#..#', '#..#', '#..#', '.##.'],
  'P': ['###.', '#..#', '###.', '#...', '#...', '#...'],
  'R': ['###.', '#..#', '###.', '#.#.', '#..#', '#..#'],
  'S': ['.###', '#...', '.##.', '...#', '...#', '###.'],
  'T': ['###', '.#.', '.#.', '.#.', '.#.', '.#.'],
  'U': ['#..#', '#..#', '#..#', '#..#', '#..#', '.##.'],
  'V': ['#..#', '#..#', '#..#', '#..#', '.##.', '.##.'],
  'Y': ['#..#', '#..#', '.##.', '.#..', '.#..', '.#..'],
  '.': ['#', '#', '', '', '', '#'].map(() => '#'), // unused override below
  ' ': ['..', '..', '..', '..', '..', '..'],
};
BASE_4X6['.'] = ['.', '.', '.', '.', '.', '#'];
BASE_4X6['.'] = [' ', ' ', ' ', ' ', ' ', '#'];

// Compact 3x5 / 4x5 uppercase glyphs for 8px tall press-any-button
const BASE_4X5 = {
  'A': ['.##.', '#..#', '####', '#..#', '#..#'],
  'B': ['###.', '#..#', '###.', '#..#', '###.'],
  'C': ['.###', '#...', '#...', '#...', '.###'],
  'E': ['####', '#...', '###.', '#...', '####'],
  'H': ['#..#', '#..#', '####', '#..#', '#..#'],
  'I': ['###', '.#.', '.#.', '.#.', '###'],
  'K': ['#..#', '#.#.', '##..', '#.#.', '#..#'],
  'L': ['#...', '#...', '#...', '#...', '####'],
  'N': ['#..#', '##.#', '#.##', '#..#', '#..#'],
  'O': ['.##.', '#..#', '#..#', '#..#', '.##.'],
  'P': ['###.', '#..#', '###.', '#...', '#...'],
  'S': ['.###', '#...', '.##.', '...#', '###.'],
  'T': ['###', '.#.', '.#.', '.#.', '.#.'],
  'U': ['#..#', '#..#', '#..#', '#..#', '.##.'],
  'Y': ['#.#', '#.#', '.#.', '.#.', '.#.'],
  ' ': ['..', '..', '..', '..', '..'],
};

// Decompose Vietnamese uppercase char into { base, shape, tone, horn }
const DIACRITIC_MAP = {
  'À': ['A', '', 'grave'], 'Á': ['A', '', 'acute'], 'Ả': ['A', '', 'hook'], 'Ã': ['A', '', 'tilde'], 'Ạ': ['A', '', 'dot'],
  'Ă': ['A', 'breve', ''], 'Ắ': ['A', 'breve', 'acute'], 'Ằ': ['A', 'breve', 'grave'], 'Ẳ': ['A', 'breve', 'hook'], 'Ẵ': ['A', 'breve', 'tilde'], 'Ặ': ['A', 'breve', 'dot'],
  'Â': ['A', 'circ', ''], 'Ấ': ['A', 'circ', 'acute'], 'Ầ': ['A', 'circ', 'grave'], 'Ẩ': ['A', 'circ', 'hook'], 'Ẫ': ['A', 'circ', 'tilde'], 'Ậ': ['A', 'circ', 'dot'],
  'Đ': ['Đ', '', ''],
  'È': ['E', '', 'grave'], 'É': ['E', '', 'acute'], 'Ẻ': ['E', '', 'hook'], 'Ẽ': ['E', '', 'tilde'], 'Ẹ': ['E', '', 'dot'],
  'Ê': ['E', 'circ', ''], 'Ế': ['E', 'circ', 'acute'], 'Ề': ['E', 'circ', 'grave'], 'Ể': ['E', 'circ', 'hook'], 'Ễ': ['E', 'circ', 'tilde'], 'Ệ': ['E', 'circ', 'dot'],
  'Ì': ['I', '', 'grave'], 'Í': ['I', '', 'acute'], 'Ỉ': ['I', '', 'hook'], 'Ĩ': ['I', '', 'tilde'], 'Ị': ['I', '', 'dot'],
  'Ò': ['O', '', 'grave'], 'Ó': ['O', '', 'acute'], 'Ỏ': ['O', '', 'hook'], 'Õ': ['O', '', 'tilde'], 'Ọ': ['O', '', 'dot'],
  'Ô': ['O', 'circ', ''], 'Ố': ['O', 'circ', 'acute'], 'Ồ': ['O', 'circ', 'grave'], 'Ổ': ['O', 'circ', 'hook'], 'Ỗ': ['O', 'circ', 'tilde'], 'Ộ': ['O', 'circ', 'dot'],
  'Ơ': ['O', 'horn', ''], 'Ớ': ['O', 'horn', 'acute'], 'Ờ': ['O', 'horn', 'grave'], 'Ở': ['O', 'horn', 'hook'], 'Ỡ': ['O', 'horn', 'tilde'], 'Ợ': ['O', 'horn', 'dot'],
  'Ù': ['U', '', 'grave'], 'Ú': ['U', '', 'acute'], 'Ủ': ['U', '', 'hook'], 'Ũ': ['U', '', 'tilde'], 'Ụ': ['U', '', 'dot'],
  'Ư': ['U', 'horn', ''], 'Ứ': ['U', 'horn', 'acute'], 'Ừ': ['U', 'horn', 'grave'], 'Ử': ['U', 'horn', 'hook'], 'Ữ': ['U', 'horn', 'tilde'], 'Ự': ['U', 'horn', 'dot'],
  'Ỳ': ['Y', '', 'grave'], 'Ý': ['Y', '', 'acute'], 'Ỷ': ['Y', '', 'hook'], 'Ỹ': ['Y', '', 'tilde'], 'Ỵ': ['Y', '', 'dot'],
};

function drawAbove(buf, W, xOff, w, shape, tone) {
  const mid = Math.floor(w / 2);
  const put = (x, y) => {
    if (x >= xOff && x < xOff + w && x >= 0 && x < W && y >= 0 && y <= 1) buf[y * W + x] = 255;
  };
  const putWide = (x, y) => {
    if (x >= 0 && x < W && y >= 0 && y <= 1) buf[y * W + x] = 255;
  };
  // Single accent uses rows 0..1 clearly; combined shape+tone stays strictly inside [xOff, xOff+w-1]!
  if (!shape && tone === 'acute') {
    put(xOff + mid + 1, 0);
    put(xOff + mid, 1);
  } else if (!shape && tone === 'grave') {
    put(xOff + mid - 1, 0);
    put(xOff + mid, 1);
  } else if (!shape && tone === 'hook') {
    put(xOff + mid, 0);
    put(xOff + mid + 1, 0);
    put(xOff + mid, 1);
  } else if (!shape && tone === 'tilde') {
    // Classic 4-pixel rising-falling-rising wave: (0,1)->(1,0)->(2,1)->(3,0)
    const tx = xOff + Math.max(0, Math.floor((w - 4) / 2));
    putWide(tx, 1);
    putWide(tx + 1, 0);
    putWide(tx + 2, 1);
    putWide(tx + 3, 0);
  } else if (shape === 'circ') {
    if (!tone || tone === 'dot') {
      // Crisp symmetric circumflex
      put(xOff + mid, 0);
      put(xOff + mid - 1, 1);
      put(xOff + mid + 1, 1);
    } else if (tone === 'acute') {
      // Keep circumflex left and acute clearly right, clamped inside glyph width
      const lx = xOff;
      const rx = xOff + w - 1;
      put(lx + 1, 0);
      put(lx, 1);
      put(lx + 2, 1);
      put(rx, 0);
      if (w >= 5) put(rx - 1, 1);
    } else if (tone === 'grave') {
      const lx = xOff;
      const rx = xOff + w - 1;
      put(lx, 0);
      if (w >= 5) put(lx + 1, 1);
      put(rx - 1, 0);
      put(rx - 2, 1);
      put(rx, 1);
    } else if (tone === 'hook') {
      const lx = xOff;
      put(lx + 1, 0);
      put(lx, 1);
      put(lx + 2, 1);
      put(xOff + w - 1, 0);
    } else if (tone === 'tilde') {
      const lx = xOff;
      put(lx, 1);
      put(lx + 1, 0);
      put(lx + 2, 1);
      put(Math.min(xOff + w - 1, lx + 3), 0);
    }
  } else if (shape === 'breve') {
    if (!tone || tone === 'dot') {
      // Crisp U-shaped breve
      put(xOff + mid - 1, 0);
      put(xOff + mid + 1, 0);
      put(xOff + mid, 1);
    } else if (tone === 'acute') {
      // Clearly separated breve (left) + acute slash (right)!
      const lx = xOff;
      const rx = xOff + w - 1;
      put(lx, 0);
      put(lx, 1);
      put(lx + 1, 1);
      put(lx + 2, 0);
      put(rx, 0);
      if (rx - 1 > lx + 2) put(rx - 1, 1);
    } else if (tone === 'grave') {
      const lx = xOff;
      const rx = xOff + w - 1;
      put(lx, 0);
      if (lx + 1 < rx - 2) put(lx + 1, 1);
      put(rx, 0);
      put(rx - 1, 1);
      put(rx - 2, 0);
    } else if (tone === 'hook') {
      const lx = xOff;
      put(lx, 0);
      put(lx + 1, 1);
      put(lx + 2, 0);
      put(xOff + w - 1, 0);
    } else if (tone === 'tilde') {
      const lx = xOff;
      put(lx, 1);
      put(lx + 1, 0);
      put(lx + 2, 1);
      put(xOff + w - 1, 0);
    }
  }
}

/**
 * Render Vietnamese uppercase string as crisp pixel alpha/RGBA buffer.
 * @param {string} text
 * @param {object} opts
 *   - variant: '6x' | '6x-tight' | '5x'
 *   - color: [r, g, b]
 *   - gap: pixel gap between characters (default 1)
 *   - spaceWidth: pixel width of space (optional)
 * @returns {{ width: number, height: number, pixels: Uint8ClampedArray }}
 */
function renderPixelText(text, opts = {}) {
  const variant = opts.variant || '6x';
  const color = opts.color || [255, 255, 255];
  const gap = opts.gap ?? 1;
  const table = variant === '5x' ? BASE_4X5 : (variant === '6x-tight' ? BASE_4X6 : BASE_5X6);
  const bodyH = variant === '5x' ? 5 : 6;
  const bodyTop = 3; // rows 0..1 above accents, row 2 gap (horns extend into row 2)
  const height = variant === '5x' ? 8 : 11; // 5x => 3+5=8; 6x => 3+6+1(gap)+1(dot)=11

  const chars = [...text];
  const glyphs = chars.map((ch) => {
    if (ch === ' ' && opts.spaceWidth != null) {
      return { ch, base: ' ', shape: '', tone: '', rows: Array(bodyH).fill(' '.repeat(opts.spaceWidth)) };
    }
    const up = ch.toUpperCase();
    const mapped = DIACRITIC_MAP[up];
    const base = mapped ? mapped[0] : up;
    const shape = mapped ? mapped[1] : '';
    const tone = mapped ? mapped[2] : '';
    const rows = table[base];
    if (!rows) throw new Error(`Missing pixel glyph for '${ch}' (base '${base}') in variant ${variant}`);
    return { ch, base, shape, tone, rows };
  });

  // Compute total width (allow 1px extra right overhang for horn on Ơ/Ư only if followed by space/end or gap>=1)
  let totalW = 0;
  for (let i = 0; i < glyphs.length; i++) {
    const g = glyphs[i];
    const gw = g.rows[0].length;
    totalW += gw;
    if (g.shape === 'horn' && opts.hornOverhang !== false) totalW += 1;
    if (i < glyphs.length - 1) totalW += (g.base === ' ' || glyphs[i + 1].base === ' ') ? 0 : gap;
  }
  const extraLeft = 0;
  const W = Math.max(1, totalW + extraLeft);
  const alpha = new Uint8Array(W * height);

  let cx = extraLeft;
  for (let i = 0; i < glyphs.length; i++) {
    const g = glyphs[i];
    const gw = g.rows[0].length;
    // Draw body
    for (let ry = 0; ry < bodyH; ry++) {
      const row = g.rows[ry];
      for (let rx = 0; rx < gw; rx++) {
        if (row[rx] === '#') {
          alpha[(bodyTop + ry) * W + (cx + rx)] = 255;
        }
      }
    }
    // Horn on Ơ / Ư: crisp hook at top-right of glyph
    if (g.shape === 'horn') {
      const hx = cx + gw;
      if (hx < W) {
        alpha[(bodyTop - 1) * W + hx] = 255;
        alpha[bodyTop * W + hx] = 255;
      }
    }
    // Above diacritics (single or stacked)
    if (g.shape === 'horn') {
      if (g.tone && g.tone !== 'dot') {
        drawAbove(alpha, W, cx, gw, '', g.tone);
      }
    } else if (g.shape || (g.tone && g.tone !== 'dot')) {
      drawAbove(alpha, W, cx, gw, g.shape, g.tone);
    }
    // Dot below (row 10 for 11px box)
    if (g.tone === 'dot') {
      if (height >= 11) {
        const dx = cx + Math.floor(gw / 2);
        if (dx >= 0 && dx < W) alpha[10 * W + dx] = 255;
      } else {
        throw new Error(`Dot-below character '${g.ch}' does not fit in ${height}px variant ${variant}`);
      }
    }
    cx += gw;
    if (g.shape === 'horn' && opts.hornOverhang !== false) cx += 1;
    if (i < glyphs.length - 1) cx += (g.base === ' ' || glyphs[i + 1].base === ' ') ? 0 : gap;
  }

  const pixels = new Uint8ClampedArray(W * height * 4);
  for (let i = 0; i < W * height; i++) {
    pixels[i * 4] = color[0];
    pixels[i * 4 + 1] = color[1];
    pixels[i * 4 + 2] = color[2];
    pixels[i * 4 + 3] = alpha[i];
  }
  return { width: W, height, pixels };
}

module.exports = { renderPixelText };
