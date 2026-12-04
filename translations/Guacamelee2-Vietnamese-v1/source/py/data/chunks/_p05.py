import json
N = "\\n"
P = "\\p"
d = {
301: "Đập vỡ cái thùng để mở khóa Huấn luyện viên Chiêu Siêu",
302: "Chooz'll này sẽ mở khóa Đập.",
303: "Chooz'll này sẽ mở khóa Húc đầu.",
304: "Đập vỡ cái thùng để mở khóa Huấn luyện viên Vật Lộn Tóm",
305: "Đập vỡ cái thùng để mở khóa Huấn luyện viên Combo Nation",
306: "Chooz'll này sẽ mở khóa Sức mạnh Pollo và Bắn Pollo cấp một.",
307: "Đập vỡ cái thùng để mở khóa Huấn luyện viên Sức mạnh Pollo",
308: "- Suy Nghĩ Vui Vẻ",
309: "- Phá Đòn Hất Văng",
310: "- Đại Bàng Xung Kích",
311: "- Nổ Impacto",
312: "- TÓM ĐƯỢC RỒI!",
313: "Móc ngược",
314: "Siêu Móc Ngược Tối Thượng",
315: "Siêu Đấm Lướt Tối Thượng",
316: "Đập",
317: "Siêu Đập Tối Thượng",
318: "Húc đầu",
319: "Siêu Húc Đầu Tối Thượng",
320: "Bắn Pollo",
321: "Siêu Bắn Pollo Tối Thượng",
322: "Siêu Trượt Pollo Tối Thượng",
323: "{SHAKY}Hự{/SHAKY} - hà - {SHAKY}hự{/SHAKY} - hà" + P
    + "-- Ô, chào người lạ!" + N + "Xin thứ lỗi, tôi đang tập cơ vai dở tay."
    + P + "Nào, cậu có muốn rèn luyện thể hình không?"
    + P + "Không cần một bộ xương già như tôi nói, cậu cũng biết" + N + "nghe giảng thôi là chưa đủ -- phải tập, tập, tập!",
324: "Mở Màn hình Kỹ năng bằng {TOGGLEMAP} để xem" + N + "các bài tập tôi chuẩn bị cho cậu."
    + P + "Chẳng mấy chốc cậu sẽ {SHAKY}CUỒN CUỘN{/SHAKY} cơ bắp cho coi!",
325: "Mm à, chào Juan."
    + P + "Ta là Uay Coco, hehe, và ngươi, ừm, sẽ" + N + "cần đến phép thuật của ta."
    + P + "Ta có thể dạy ngươi rút sức mạnh lớn hơn," + N + "aha, từ mm {WAVEY}chiêu đặc biệt{/WAVEY} của ngươi.",
326: "Hoàn thành, mm, các nhiệm vụ trong Màn hình Kỹ năng ({TOGGLEMAP})," + N + "phải, và ta sẽ cho ngươi thấy sức mạnh lớn, mm ha.",
327: "Chà, giờ vẫn còn luchador bé tí thế này sao??"
    + P + "Hứ, nhìn dáng đứng là biết cậu chẳng biết" + N + "suplex xoáy bốn vòng là gì đâu."
    + P + "Cậu qua mặt được mấy bộ xương mục nát," + N + "nhưng thiếu *kỹ thuật* thì đừng hòng trụ ở Lucha.",
328: "Vào Màn hình Kỹ năng và ta sẽ bắt đầu huấn luyện kỹ năng vật lộn" + N + "cho cậu. Cậu còn phải theo kịp nhiều thứ đấy.",
329: "Trông cậu bối rối. Chưa từng nghe tên tôi à?" + N + "Thật vô lý!"
    + P + "Tôi, Rooster Ramirez, không cần giới thiệu!" + N + "Niềm tự hào Pio City, Con Trai Vàng, khỏi xin ký!"
    + P + "Lời tiên tri về {RGBA(255,255,0,255)}Quả Trứng Vàng{/rgba} đưa tôi tới." + N + "Cậu còn nhiều điều phải học để nó ứng nghiệm..."
    + P + "Ai giỏi hơn tôi, mào đẹp nhất trường cấp ba," + N + "để dạy cậu đường lối {RGBA(255,255,0,255)}Quả Trứng Vàng{/rgba}!?"
    + P + "Cậu sẽ là đệ tử hăng hái của tôi, padawan trẻ.  ",
330: "Đi xem các nhiệm vụ gà tôi đã giao" + N + "cho cậu trong Màn hình Kỹ năng đi."
    + P + "Biết đâu chẳng bao lâu nữa cậu sẽ có huy chương bạc trên" + N + "ngực, ha ha. (Khó đấy...)",
331: "Huấn luyện FlameFace",
332: "Vàng {TARGET_COUNT}",
333: "Hạ vật thể",
334: "Thu rương vàng: {COUNT}/{TARGET_COUNT}",
335: "Thu rương vàng khi chơi Co-op: {COUNT}/{TARGET_COUNT}",
336: "Thu rương tim: {COUNT}/{TARGET_COUNT}",
337: "Thu rương tim khi chơi Co-op: {COUNT}/{TARGET_COUNT}",
338: "Thu rương Thể lực: {COUNT}/{TARGET_COUNT}",
339: "Thu rương Thể lực khi chơi Co-op: {COUNT}/{TARGET_COUNT}",
340: "Hạ gục: {COUNT}/{TARGET_COUNT}",
341: "Hạ kẻ địch khi chơi Co-op: {COUNT}/{TARGET_COUNT}",
342: "Cạn Thể lực: {COUNT}/{TARGET_COUNT}",
343: "Hoàn thành nhiệm vụ: {TEXT}",
344: "Dùng Combo 3 đòn lên kẻ địch: {COUNT}/{TARGET_COUNT}",
345: "Thực hiện chiêu {TEXT}: {COUNT}/{TARGET_COUNT}",
346: "Thử thực hiện chiêu {TEXT}: {COUNT}/{TARGET_COUNT}",
347: "Thực hiện combo {TEXT}: {COUNT}/{TARGET_COUNT}",
348: "Thực hiện Combo {VALUE} đòn: {COUNT}/{TARGET_COUNT}",
349: "Chạy: {COUNT}/{TARGET_COUNT} mét",
350: "Bay: {COUNT}/{TARGET_COUNT} mét",
351: "Phá khiên: {COUNT}/{TARGET_COUNT}",
352: "Hồi sinh: {COUNT}/{TARGET_COUNT}",
353: "Hồi sinh khi chơi Co-op: {COUNT}/{TARGET_COUNT}",
354: "Né kẻ địch: {COUNT}/{TARGET_COUNT}",
355: "Né rồi Tấn công bằng Jaguar: {COUNT}/{TARGET_COUNT}",
356: "Ném kẻ địch bằng Coscorrona ở Đền Rắn: {COUNT}/{TARGET_COUNT}",
357: "Mở khóa {TEXT}",
358: "Hạ kẻ địch khi đầy máu: {COUNT}/{TARGET_COUNT}",
359: "Hạ kẻ địch khi còn ít máu: {COUNT}/{TARGET_COUNT}",
360: "Hạ kẻ địch bằng {TEXT}: {COUNT}/{TARGET_COUNT}",
361: "Hạ kẻ địch chỉ bằng {TEXT}: {COUNT}/{TARGET_COUNT}",
362: "Hạ kẻ địch dùng {TEXT}: {COUNT}/{TARGET_COUNT}",
363: "Hạ kẻ địch một đòn bằng {TEXT}: {COUNT}/{TARGET_COUNT}",
364: "Hạ gục bằng mọi người chơi Co-op: {COUNT}/{TARGET_COUNT}",
365: "Hạ gục khi là Gà: {COUNT}/{TARGET_COUNT}",
}
inp = json.load(open("chunk_05.in.json", encoding="utf-8"))
out = [{"id": x["id"], "vi": d[x["id"]]} for x in inp]
json.dump(out, open("chunk_05.out.json", "w", encoding="utf-8"), ensure_ascii=False, indent=1)
