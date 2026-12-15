using QuanLyNhaThuoc.Exceptions;

namespace QuanLyNhaThuoc.Domain.Models;

public enum BatchStatus { Available, NearExpiry, Expired, Quarantined, Depleted }
public enum AlertType { NearExpiry, Expired }

public class BatchLot
{
    public string BatchNumber { get; }
    public Medicine Medicine { get; }
    public Supplier Supplier { get; }
    public DateOnly ExpiryDate { get; }
    public int QuantityAvailable { get; private set; }
    public decimal ImportPrice { get; }
    public BatchStatus Status { get; private set; }

    public BatchLot(string batchNumber, Medicine medicine, Supplier supplier,
                    DateOnly expiryDate, int quantityAvailable, decimal importPrice,
                    BatchStatus status = BatchStatus.Available)
    {
        if (string.IsNullOrWhiteSpace(batchNumber)) throw new ArgumentException("Số lô không được trống.");
        if (quantityAvailable < 0 || importPrice < 0) throw new ArgumentException("Số lượng và giá nhập không được âm.");

        BatchNumber = batchNumber.Trim();
        Medicine = medicine ?? throw new ArgumentNullException(nameof(medicine));
        Supplier = supplier ?? throw new ArgumentNullException(nameof(supplier));
        ExpiryDate = expiryDate;
        QuantityAvailable = quantityAvailable;
        ImportPrice = importPrice;
        Status = status;
    }

    public bool IsSellable(DateOnly today) =>
        (Status == BatchStatus.Available || Status == BatchStatus.NearExpiry)
        && QuantityAvailable > 0
        && ExpiryDate > today;

    public void DeductStock(int qty, DateOnly today)
    {
        if (!IsSellable(today))
            throw new PharmacyException($"Lô {BatchNumber} ở trạng thái {Status} hoặc đã hết hạn, cấm xuất bán.");
        if (qty <= 0 || qty > QuantityAvailable)
            throw new InsufficientStockException($"Số lượng xuất ({qty}) vượt tồn khả dụng của lô {BatchNumber}.");

        QuantityAvailable -= qty;
        if (QuantityAvailable == 0) Status = BatchStatus.Depleted;
    }

    public AlertType? EvaluateExpiry(DateOnly today, int warningDays)
    {
        if (QuantityAvailable <= 0 || Status == BatchStatus.Quarantined) return null;

        int daysLeft = ExpiryDate.DayNumber - today.DayNumber;
        if (daysLeft <= 0)
        {
            Status = BatchStatus.Expired;
            return AlertType.Expired;
        }
        if (daysLeft <= warningDays)
        {
            Status = BatchStatus.NearExpiry;
            return AlertType.NearExpiry;
        }
        return null;
    }

    public void Quarantine() => Status = BatchStatus.Quarantined;
}