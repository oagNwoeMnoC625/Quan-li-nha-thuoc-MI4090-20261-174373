// UI/ConsoleUI.cs
namespace QuanLyNhaThuoc.UI;

public class ConsoleUI
{
    private readonly PharmacyController _controller;
    private readonly DateOnly _today;

    public ConsoleUI(PharmacyController controller, DateOnly today)
    {
        _controller = controller;
        _today = today;
    }

    private static string ReadLine(string prompt)
    {
        Console.Write(prompt);
        return Console.ReadLine()?.Trim() ?? string.Empty;
    }

    private static int ReadInt(string prompt)
    {
        while (true)
        {
            if (int.TryParse(ReadLine(prompt), out int value)) return value;
            Console.WriteLine("  -> Vui lòng nhập số nguyên hợp lệ.");
        }
    }

    public void Start()
    {
        while (true)
        {
            Console.WriteLine($"\n=== QUẢN LÝ NHÀ THUỐC ({_today:yyyy-MM-dd}) | {_controller.ActivePharmacist.GetDisplaySignature()} ===");
            Console.WriteLine("1. Xem danh mục & Tồn kho theo lô");
            Console.WriteLine("2. Nhập lô thuốc mới (UC01)");
            Console.WriteLine("3. Đăng ký đơn thuốc bác sĩ (UC02)");
            Console.WriteLine("4. Bán thuốc & Lập hóa đơn FEFO (UC03)");
            Console.WriteLine("5. Quét hạn sử dụng & Cảnh báo Observer (UC04)");
            Console.WriteLine("6. Cách ly lô thuốc lỗi & Truy xuất hóa đơn (UC05)");
            Console.WriteLine("0. Thoát");

            switch (ReadInt("Chọn chức năng (0-6): "))
            {
                case 1: ShowInventory(); break;
                case 2: ShowReceiveBatch(); break;
                case 3: ShowRegisterPrescription(); break;
                case 4: ShowCreateInvoice(); break;
                case 5: Console.WriteLine(_controller.HandleExpiryScan(_today).Message); break;
                case 6:
                    var batchNo = ReadLine("Nhập số lô cần cách ly: ");
                    Console.WriteLine(_controller.HandleQuarantineAndTrace(batchNo).Message);
                    break;
                case 0: return;
                default: Console.WriteLine("Lựa chọn không hợp lệ."); break;
            }
        }
    }

    private void ShowInventory()
    {
        Console.WriteLine("\n--- TỒN KHO THEO LÔ ---");
        foreach (var lot in _controller.GetAllBatches())
        {
            Console.WriteLine($"{lot.BatchNumber,-12} | {lot.Medicine.MedicineId,-10} | {lot.Medicine.Name,-18} | HSD: {lot.ExpiryDate:yyyy-MM-dd} | Tồn: {lot.QuantityAvailable,4} | {lot.Status}");
        }
    }

    private void ShowReceiveBatch()
    {
        var res = _controller.HandleReceiveBatch(
            ReadLine("Số lô: "), ReadLine("Mã thuốc: "), ReadLine("Mã NCC: "),
            ReadLine("HSD (yyyy-MM-dd): "), ReadInt("Số lượng: "),
            decimal.TryParse(ReadLine("Giá nhập: "), out var p) ? p : -1, _today);
        Console.WriteLine(res.Message);
    }

    private void ShowRegisterPrescription()
    {
        var meds = ReadLine("Mã thuốc trong đơn (cách nhau dấu phẩy): ")
            .Split(',', StringSplitOptions.RemoveEmptyEntries | StringSplitOptions.TrimEntries);
        var res = _controller.HandleRegisterPrescription(
            ReadLine("Mã đơn: "), ReadLine("Mã BN: "), ReadLine("CCHN bác sĩ: "),
            _today, ReadLine("Hiệu lực đến (yyyy-MM-dd): "), meds);
        Console.WriteLine(res.Message);
    }

    private void ShowCreateInvoice()
    {
        var patId = ReadLine("Mã bệnh nhân (Enter bỏ qua): ");
        var rxId = ReadLine("Mã đơn thuốc (Enter nếu OTC): ");
        var cart = new List<(string, int)>();
        while (true)
        {
            var medId = ReadLine("Mã thuốc (gõ 'done' để xong): ");
            if (medId.Equals("done", StringComparison.OrdinalIgnoreCase) || string.IsNullOrEmpty(medId)) break;
            cart.Add((medId, ReadInt("Số lượng: ")));
        }
        bool useIns = ReadLine("Áp dụng BHYT? (y/n): ").Equals("y", StringComparison.OrdinalIgnoreCase);
        Console.WriteLine(_controller.HandleCreateInvoice(patId, rxId, cart, useIns, _today).Message);
    }
}