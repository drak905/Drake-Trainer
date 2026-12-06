import com.orangepixel.utils.ViText;

/** Offline test of the literal lookup (exact, rules, fragments): built strings the game really makes. No game started. */
public class ViTextTest {
    static int fail = 0;

    static void eq(String in, String want) {
        String got = ViText.tr(in);
        boolean ok = want.equals(got);
        if (!ok) {
            fail++;
        }
        System.out.println((ok ? "ok   " : "FAIL ") + "[" + in.replace("\n", "\\n") + "] -> [" + got.replace("\n", "\\n") + "]" + (ok ? "" : " wanted [" + want.replace("\n", "\\n") + "]"));
    }

    public static void main(String[] a) {
        ViText.init();
        eq("Play", "Chơi");
        eq("Exit", "Lối ra");
        eq("exit", "thoát");
        eq("~6:back", "~6:quay lại");
        eq("Found Boots", "Tìm thấy Boots");
        eq("translocating space 42%", "đang dịch chuyển không gian 42%");
        eq("completed: 12.50 %", "hoàn thành: 12.50 %");
        eq("card 3 / 78 (passive)", "thẻ 3 / 78 (bị động)");
        eq("card 3 / 78", "thẻ 3 / 78");
        eq("Alien 4 / 28", "Quái vật 4 / 28");
        eq("Entity 4 / 28", "Thực thể 4 / 28");
        eq("Attack:[YELLOW]3[]\nDefense:[YELLOW]2[]\nTech:[YELLOW]1[]", "Tấn công:[YELLOW]3[]\nPhòng thủ:[YELLOW]2[]\nCông nghệ:[YELLOW]1[]");
        eq("Tăng [YELLOW]+1 tấn công[]\n Deal [YELLOW]5 damage[].", "Tăng [YELLOW]+1 tấn công[]\n Gây [YELLOW]5 sát thương[].");
        eq("x\n [YELLOW]3[] defence.\n Gain 4 [YELLOW]HP[]\n Lose 2 [YELLOW]HP[]\n [YELLOW]+1 card[]\n DAMAGED", "x\n [YELLOW]3[] phòng thủ.\n Hồi 4 [YELLOW]HP[]\n Mất 2 [YELLOW]HP[]\n [YELLOW]+1 thẻ[]\n HỎNG");
        eq("Playtime:2 hours 5 minutes", "Thời gian chơi:2 giờ 5 phút");
        eq("Playtime:40 seconds....", "Thời gian chơi:40 giây....");
        eq("3 days, 1:20 minutes 5 seconds.", "3 ngày, 1:20 phút 5 giây.");
        eq(":12 minutes", ":12 phút");
        eq("Challenge:Bóng tối", "Thử thách:Bóng tối");
        eq("Daily Run (3h 20m)", "Hằng ngày (3h 20m)");
        eq("New daily in:3h", "Ván hằng ngày mới sau:3h");
        eq("Tiếp tục saved game.", "Tiếp tục ván đã lưu.");
        eq("Level 4 - Ổ nhện", "Màn 4 - Ổ nhện");
        eq("Type: [YELLOW]Humanoid[].", "Loại: [YELLOW]Hình người[].");
        eq("Type: [YELLOW]Cybernetic[].", "Loại: [YELLOW]Người máy[].");
        eq("Cybergon", "Cybergon");
        eq("Speed: [YELLOW]+2[] turns.", "Tốc độ: [YELLOW]+2[] lượt.");
        eq("Points available: [YELLOW]3", "Điểm còn lại: [YELLOW]3");
        eq("  Strength:3", "  Sức mạnh:3");
        eq("  Life:24", "  Máu:24");
        eq("tip:Cố luôn có một thẻ phòng thủ đang chơi.", "Mẹo: Cố luôn có một thẻ phòng thủ đang chơi.");
        eq("[ ] fullscreen", "[ ] toàn màn hình");
        eq("window 1280x720", "cửa sổ 1280x720");
        eq("~4 to close", "~4 để đóng");
        eq("[X] to close", "[X] để đóng");
        eq("~d + ~0 to continue", "~d + ~0 để tiếp tục");
        eq("unknown english text", "unknown english text");
        ViText.viMode = false;
        eq("Play", "Play");
        System.out.println(fail == 0 ? "ALL OK" : ("FAILURES: " + fail));
        System.exit(fail == 0 ? 0 : 1);
    }
}
