// Services/InventoryService.cs
using QuanLyNhaThuoc.Config;
using QuanLyNhaThuoc.Domain.Models;
using QuanLyNhaThuoc.Domain.Observer;
using QuanLyNhaThuoc.Domain.Strategy;
using QuanLyNhaThuoc.Exceptions;
using QuanLyNhaThuoc.Repositories;

namespace QuanLyNhaThuoc.Services;

public class InventoryService
{
    private readonly IBatchRepository _batchRepo;
    private readonly IStockAllocationStrategy _allocationStrategy;
    private readonly ExpiryAlertManager _alertManager;
    private readonly AppConfig _config;

    public InventoryService(IBatchRepository batchRepo, IStockAllocationStrategy allocationStrategy,
                            ExpiryAlertManager alertManager, AppConfig config)
    {
        _batchRepo = batchRepo;
        _allocationStrategy = allocationStrategy;
        _alertManager = alertManager;
        _config = config;
    }

    public void ReceiveBatchLot(BatchLot lot, DateOnly today)
    {
        if (!lot.Supplier.IsLicenseActive)
            throw new PharmacyException($"Nhà cung cấp {lot.Supplier.Name} chưa có giấy phép hợp lệ.");

        int shelfLife = lot.ExpiryDate.DayNumber - today.DayNumber;
        if (shelfLife < _config.MinImportShelfLifeDays)
            throw new PharmacyException($"Hạn dùng lô nhập phải tối thiểu {_config.MinImportShelfLifeDays} ngày.");

        _batchRepo.Save(lot);
    }

    public IReadOnlyList<(BatchLot Lot, int Quantity)> AllocateAndDeduct(Medicine medicine, int qty, DateOnly today)
    {
        var lots = _batchRepo.FindByMedicineId(medicine.MedicineId);
        var plan = _allocationStrategy.Allocate(lots, qty, today);

        foreach (var (lot, takeQty) in plan)
        {
            lot.DeductStock(takeQty, today);
            _batchRepo.Save(lot);
        }
        return plan;
    }

    public int ScanExpiringBatches(DateOnly today)
    {
        int alertCount = 0;
        foreach (var lot in _batchRepo.FindAll())
        {
            var alertType = lot.EvaluateExpiry(today, _config.ExpiryWarningDays);
            if (alertType.HasValue)
            {
                int daysLeft = lot.ExpiryDate.DayNumber - today.DayNumber;
                _alertManager.NotifyAll(new ExpiryAlertEvent(lot, alertType.Value, daysLeft));
                _batchRepo.Save(lot);
                alertCount++;
            }
        }
        return alertCount;
    }

    public void QuarantineBatch(string batchNumber)
    {
        var lot = _batchRepo.FindByBatchNumber(batchNumber)
                  ?? throw new PharmacyException($"Không tìm thấy lô: {batchNumber}");
        lot.Quarantine();
        _batchRepo.Save(lot);
    }
}