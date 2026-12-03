# Rogue Legacy — Hướng Dẫn Việt Hóa & Quy Chuẩn Thuật Ngữ

Bản Việt hóa **Rogue Legacy** dịch toàn bộ **1.619 chuỗi** trong `RogueCastle.Resources.LocStrings.resources` (giao diện, hướng dẫn, lớp nhân vật, đặc tính/bệnh lý di truyền, trang bị, rune, kỹ năng lâu đài, nhật ký, hội thoại NPC, tên quái vật và kết thúc).

## Quy tắc kỹ thuật bắt buộc
1. **Giữ nguyên 100% mã giữ chỗ (Placeholders)**:
   - `{0}`, `{1}` — tham số chuỗi động (`string.Format`)
   - `[x]`, `[y]` — bộ đếm hoạt động cộng đồng
   - `[Input:...]`, `[Button:...]` — biểu tượng nút bấm được `KeyIconTextObj` vẽ thành icon (`[Input:25]`, `[Button:LeftStick]`, `[Input:PLAYER_DASHLEFT]`, v.v.)
   - **Cảnh báo:** `KeyIconTextObj` sẽ văng ngoại lệ nếu có dấu `[` mà thiếu `]` đóng! Không bao giờ tự ý thêm dấu `[` hoặc `]` ngoài mã gốc.
2. **Giữ nguyên chuỗi rỗng**: Các khóa có giá trị `""` hoặc `" "` trong tiếng Anh phải giữ nguyên y hệt.
3. **Ngắt dòng**: `\\n` hoặc xuống dòng `\n` được giữ hợp lý để không tràn khung thoại/chú thích.
4. **Font hiển thị**: `RogueLegacyVietnamese.dll` dựng sẵn 4 bảng font `SpriteFont` từ **Noto Sans Regular / Bold** lúc khởi động game (`ViRegular`, `ViLarge`, `ViBold`, `ViSmall`), hỗ trợ đủ 134 ký tự tiếng Việt có dấu dựng sẵn mà không sửa các file `.xnb` gốc.

## Bảng thuật ngữ chuẩn (Glossary)
- **Knight / Paladin**: Hiệp Sĩ / Thánh Hiệp Sĩ
- **Mage / Archmage**: Pháp Sư / Đại Pháp Sư
- **Barbarian**: Man Di / Man Di Chúa
- **Knave / Assassin**: Đạo Tặc / Sát Thủ
- **Shinobi / Hokage**: Nhẫn Giả / Hỏa Ảnh
- **Miner / Spelunker**: Thợ Mỏ / Thám Hiểm Hang
- **Spellsword**: Kiếm Phép
- **Lich / Lich King**: Pháp Sư Xác Sống / Vua Xác Sống
- **Dragon**: Long Nhân
- **Traitor**: Kẻ Phản Bội
- **Charon**: Charon (Người Lái Đò)
- **Blacksmith / Enchantress / Architect**: Thợ Rèn / Pháp Sư Phù Phép / Kiến Trúc Sư
- **Blueprint / Rune / Trait**: Bản Thiết Kế / Cổ Ngữ (Rune) / Đặc Tính (hoặc Dị Tật)
- **Castle / Garden / Tower / Dungeon**: Lâu Đài Hamson / Rừng Abkhazia / Tháp Maya / Hầm Ngục Bóng Tối
- **Mana / HP / Strength / Magic / Armor / Equip**: Mana / Máu / Sức Mạnh / Ma Thuật / Giáp / Tải Trọng
