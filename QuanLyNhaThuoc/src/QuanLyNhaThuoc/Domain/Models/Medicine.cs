using QuanLyNhaThuoc.Exceptions;

namespace QuanLyNhaThuoc.Domain.Models;

public abstract class Medicine
{
    public string MedicineId { get; }
    public string Name { get; private set; }
    public string ActiveIngredient { get; private set; }
    public decimal UnitPrice { get; private set; }
    public int MinStockThreshold { get; private set; }

    protected Medicine(string medicineId, string name, string activeIngredient,
                       decimal unitPrice, int minStockThreshold)
    {
        if (string.IsNullOrWhiteSpace(medicineId) || string.IsNullOrWhiteSpace(name))
            throw new ArgumentException("Mã thuốc và tên thuốc không được để trống.");

        MedicineId = medicineId.Trim();
        Name = name.Trim();
        ActiveIngredient = activeIngredient.Trim();
        UpdateUnitPrice(unitPrice);
        if (minStockThreshold < 0) throw new ArgumentException("Ngưỡng tồn kho không được âm.");
        MinStockThreshold = minStockThreshold;
    }

    public void UpdateUnitPrice(decimal newPrice)
    {
        if (newPrice <= 0) throw new ArgumentException("Đơn giá thuốc phải lớn hơn 0.");
        UnitPrice = newPrice;
    }

    public abstract void ValidateSale(Prescription? prescription, int quantity, DateOnly today);
}

public class PrescriptionMedicine : Medicine
{
    public string RestrictedLevel { get; }
    public bool RequiresDoctorSignature { get; }

    public PrescriptionMedicine(string medicineId, string name, string activeIngredient,
                                decimal unitPrice, int minStockThreshold,
                                string restrictedLevel = "ANTIBIOTIC", bool requiresDoctorSignature = true)
        : base(medicineId, name, activeIngredient, unitPrice, minStockThreshold)
    {
        RestrictedLevel = restrictedLevel;
        RequiresDoctorSignature = requiresDoctorSignature;
    }

    public override void ValidateSale(Prescription? prescription, int quantity, DateOnly today)
    {
        if (quantity <= 0) throw new PharmacyException("Số lượng mua phải lớn hơn 0.");
        if (prescription is null)
            throw new InvalidPrescriptionException($"Thuốc kê đơn [{Name}] bắt buộc phải có đơn bác sĩ.");
        if (!prescription.IsValid(today))
            throw new InvalidPrescriptionException($"Đơn thuốc {prescription.PrescriptionId} đã hết hạn hoặc đã cấp phát.");
        if (!prescription.ContainsMedicine(MedicineId))
            throw new InvalidPrescriptionException($"Thuốc [{Name}] không nằm trong đơn {prescription.PrescriptionId}.");
        if (RequiresDoctorSignature && !prescription.HasValidDoctorLicense())
            throw new InvalidPrescriptionException("Đơn thuốc thiếu mã chứng chỉ hành nghề bác sĩ.");
    }
}

public class OTCMedicine : Medicine
{
    public int MaxQtyPerTransaction { get; }

    public OTCMedicine(string medicineId, string name, string activeIngredient,
                       decimal unitPrice, int minStockThreshold, int maxQtyPerTransaction = 20)
        : base(medicineId, name, activeIngredient, unitPrice, minStockThreshold)
    {
        if (maxQtyPerTransaction <= 0) throw new ArgumentException("Giới hạn mua tối đa phải > 0.");
        MaxQtyPerTransaction = maxQtyPerTransaction;
    }

    public override void ValidateSale(Prescription? prescription, int quantity, DateOnly today)
    {
        if (quantity <= 0) throw new PharmacyException("Số lượng mua phải lớn hơn 0.");
        if (quantity > MaxQtyPerTransaction)
            throw new PharmacyException($"Thuốc OTC [{Name}] chỉ được bán tối đa {MaxQtyPerTransaction} đơn vị/lần.");
    }
}