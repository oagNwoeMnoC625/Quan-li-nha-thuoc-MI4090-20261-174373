using System.Text;
using QuanLyNhaThuoc.Config;
using QuanLyNhaThuoc.Domain.Models;
using QuanLyNhaThuoc.Domain.Strategy;
using QuanLyNhaThuoc.Exceptions;
using QuanLyNhaThuoc.Repositories;
using QuanLyNhaThuoc.Services;

namespace QuanLyNhaThuoc.UI;

public record ActionResult(bool Success, string Message);

public class PharmacyController
{
    private readonly InventoryService _inventoryService;
    private readonly SalesService _salesService;
    private readonly IBatchRepository _batchRepo;
    private readonly IInvoiceRepository _invoiceRepo;
    private readonly AppConfig _config;

    private readonly Dictionary<string, Medicine> _medicines = new(StringComparer.OrdinalIgnoreCase);
    private readonly Dictionary<string, Supplier> _suppliers = new(StringComparer.OrdinalIgnoreCase);
    private readonly Dictionary<string, Patient> _patients = new(StringComparer.OrdinalIgnoreCase);
    private readonly Dictionary<string, Prescription> _prescriptions = new(StringComparer.OrdinalIgnoreCase);

    public Pharmacist ActivePharmacist { get; }

    public PharmacyController(InventoryService inventoryService, SalesService salesService,
                              IBatchRepository batchRepo, IInvoiceRepository invoiceRepo,
                              AppConfig config, Pharmacist activePharmacist)
    {
        _inventoryService = inventoryService;
        _salesService = salesService;
        _batchRepo = batchRepo;
        _invoiceRepo = invoiceRepo;
        _config = config;
        ActivePharmacist = activePharmacist;
    }

    public void RegisterMedicine(Medicine m) => _medicines[m.MedicineId] = m;
    public void RegisterSupplier(Supplier s) => _suppliers[s.SupplierId] = s;
    public void RegisterPatient(Patient p) => _patients[p.PatientId] = p;
    public IReadOnlyCollection<Medicine> GetAllMedicines() => _medicines.Values;
    public IReadOnlyList<BatchLot> GetAllBatches() => _batchRepo.FindAll();

    public ActionResult HandleReceiveBatch(string batchNo, string medId, string supId,
                                           string expiryIso, int qty, decimal importPrice, DateOnly today)
    {
        try
        {
            if (!_medicines.TryGetValue(medId, out var med)) return new(false, $"Không tìm thấy thuốc: {medId}");
            if (!_suppliers.TryGetValue(supId, out var sup)) return new(false, $"Không tìm thấy NCC: {supId}");

            var expDate = DateOnly.Parse(expiryIso);
            var lot = new BatchLot(batchNo, med, sup, expDate, qty, importPrice);
            _inventoryService.ReceiveBatchLot(lot, today);
            return new(true, $"Nhập lô {batchNo} ({med.Name}, SL: {qty}, HSD: {expDate:yyyy-MM-dd}) thành công.");
        }
        catch (PharmacyException ex) { return new(false, $"[VI PHẠM NGHIỆP VỤ] {ex.Message}"); }
        catch (Exception ex) { return new(false, $"[LỖI NHẬP LIỆU] {ex.Message}"); }
    }

    public ActionResult HandleRegisterPrescription(string rxId, string patientId, string doctorLicense,
                                                   DateOnly issuedDate, string validUntilIso, IEnumerable<string> medIds)
    {
        try
        {
            if (!_patients.TryGetValue(patientId, out var pat)) return new(false, $"Không tìm thấy bệnh nhân: {patientId}");
            var rx = new Prescription(rxId, pat, doctorLicense, issuedDate, DateOnly.Parse(validUntilIso), medIds);
            _prescriptions[rxId] = rx;
            return new(true, $"Đã ghi nhận đơn thuốc {rxId} cho bệnh nhân {pat.FullName}.");
        }
        catch (Exception ex) { return new(false, $"[LỖI ĐƠN THUỐC] {ex.Message}"); }
    }

    public ActionResult HandleCreateInvoice(string patientId, string rxId,
                                            List<(string MedId, int Qty)> cartIds,
                                            bool applyInsurance, DateOnly today)
    {
        try
        {
            Patient? patient = string.IsNullOrWhiteSpace(patientId) ? null
                : (_patients.TryGetValue(patientId, out var p) ? p : throw new PharmacyException($"Không thấy BN: {patientId}"));

            Prescription? rx = string.IsNullOrWhiteSpace(rxId) ? null
                : (_prescriptions.TryGetValue(rxId, out var r) ? r : throw new PharmacyException($"Không thấy đơn: {rxId}"));

            var cart = cartIds.Select(c =>
                (_medicines.TryGetValue(c.MedId, out var m) ? m : throw new PharmacyException($"Không thấy thuốc: {c.MedId}"), c.Qty)
            ).ToList();

            IPricingStrategy pricing = applyInsurance
                ? (patient?.HasValidInsurance() == true
                    ? new InsurancePricing(_config.InsuranceDefaultCoverage)
                    : throw new PharmacyException("Bệnh nhân không có thẻ BHYT hợp lệ."))
                : new StandardPricing();

            var invoice = _salesService.CreateInvoice(ActivePharmacist, patient, rx, cart, pricing, today);
            var sb = new StringBuilder();
            sb.AppendLine($"Xuất hóa đơn {invoice.InvoiceId} thành công!");
            foreach (var item in invoice.Items)
            {
                sb.AppendLine($"  - {item.BatchLot.Medicine.Name} | Lô: {item.BatchLot.BatchNumber} | SL: {item.Quantity} | {item.SubTotal:N0} VND");
            }
            sb.Append($"=> TỔNG THANH TOÁN: {invoice.TotalAmount:N0} VND");
            return new(true, sb.ToString());
        }
        catch (InvalidPrescriptionException ex) { return new(false, $"[LỖI ĐƠN THUỐC] {ex.Message}"); }
        catch (InsufficientStockException ex) { return new(false, $"[LỖI TỒN KHO] {ex.Message}"); }
        catch (PharmacyException ex) { return new(false, $"[LỖI NGHIỆP VỤ] {ex.Message}"); }
        catch (Exception ex) { return new(false, $"[LỖI HỆ THỐNG] {ex.Message}"); }
    }

    public ActionResult HandleExpiryScan(DateOnly today)
    {
        int count = _inventoryService.ScanExpiringBatches(today);
        return new(true, $"Hoàn tất quét kho: phát hiện {count} lô cần cảnh báo / đã cách ly.");
    }

    public ActionResult HandleQuarantineAndTrace(string batchNo)
    {
        try
        {
            _inventoryService.QuarantineBatch(batchNo);
            var affected = _invoiceRepo.FindByBatchNumber(batchNo);
            var sb = new StringBuilder();
            sb.AppendLine($"Đã cách ly lô {batchNo}. Số hóa đơn bị ảnh hưởng: {affected.Count}");
            foreach (var inv in affected) sb.AppendLine($"  - {inv.InvoiceId} ({inv.TotalAmount:N0} VND)");
            return new(true, sb.ToString().TrimEnd());
        }
        catch (PharmacyException ex) { return new(false, $"[LỖI CÁCH LY] {ex.Message}"); }
    }
}