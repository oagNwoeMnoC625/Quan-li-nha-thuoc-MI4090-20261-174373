using QuanLyNhaThuoc.Config;
using QuanLyNhaThuoc.Domain.Models;
using QuanLyNhaThuoc.Domain.Observer;
using QuanLyNhaThuoc.Domain.Strategy;
using QuanLyNhaThuoc.Exceptions;
using QuanLyNhaThuoc.Repositories;
using QuanLyNhaThuoc.Services;
using Xunit;

namespace QuanLyNhaThuoc.Tests;

public class PharmacySystemTests
{
    private readonly DateOnly _today = new(2026, 12, 16);
    private readonly Supplier _supValid = new("SUP-1", "DHG", "GDP-1", "0900", true);
    private readonly Supplier _supInvalid = new("SUP-2", "BadSup", "GDP-0", "0901", false);
    private readonly PrescriptionMedicine _rxMed = new("RX-1", "Augmentin", "Amoxicillin", 20000, 10);
    private readonly OTCMedicine _otcMed = new("OTC-1", "Panadol", "Paracetamol", 10000, 10, 5);
    private readonly Pharmacist _pharmacist = new("DS-1", "An", "CCHN-1");
    private readonly Patient _patient = new("BN-1", "Bình", "0911", "BHYT-01");

    private (InMemoryBatchRepository, InMemoryInvoiceRepository, InventoryService, SalesService) CreateSystem()
    {
        var bRepo = new InMemoryBatchRepository();
        var iRepo = new InMemoryInvoiceRepository();
        var alertMgr = new ExpiryAlertManager();
        alertMgr.Subscribe(new AutoQuarantineObserver());
        var invSvc = new InventoryService(bRepo, new FEFOStrategy(), alertMgr, new AppConfig());
        var salesSvc = new SalesService(invSvc, iRepo);
        return (bRepo, iRepo, invSvc, salesSvc);
    }

    [Fact] // TC01: Nhập lô hợp lệ (BR05)
    public void TC01_ReceiveValidBatch_ShouldSucceed()
    {
        var (bRepo, _, invSvc, _) = CreateSystem();
        invSvc.ReceiveBatchLot(new BatchLot("L1", _otcMed, _supValid, new DateOnly(2027, 6, 1), 50, 7000), _today);
        Assert.Equal(50, bRepo.FindByBatchNumber("L1")?.QuantityAvailable);
    }

    [Fact] // TC02: Chặn nhập lô hạn dùng dưới 60 ngày (BR05)
    public void TC02_ReceiveShortShelfLifeBatch_ShouldThrow()
    {
        var (_, _, invSvc, _) = CreateSystem();
        Assert.Throws<PharmacyException>(() =>
            invSvc.ReceiveBatchLot(new BatchLot("L-SHORT", _otcMed, _supValid, new DateOnly(2027, 1, 10), 10, 7000), _today));
    }

    [Fact] // TC03: Chặn nhập lô từ NCC không có giấy phép (BR05)
    public void TC03_ReceiveFromUnlicensedSupplier_ShouldThrow()
    {
        var (_, _, invSvc, _) = CreateSystem();
        Assert.Throws<PharmacyException>(() =>
            invSvc.ReceiveBatchLot(new BatchLot("L-BAD", _otcMed, _supInvalid, new DateOnly(2027, 8, 1), 10, 7000), _today));
    }

    [Fact] // TC04: Thuốc OTC mua hợp lệ & chặn vượt giới hạn (BR02)
    public void TC04_OTCMedicine_ValidAndExceedLimit()
    {
        var (_, _, invSvc, salesSvc) = CreateSystem();
        invSvc.ReceiveBatchLot(new BatchLot("L-OTC", _otcMed, _supValid, new DateOnly(2027, 8, 1), 20, 7000), _today);
        var inv = salesSvc.CreateInvoice(_pharmacist, null, null, new[] { ((Medicine)_otcMed, 3) }, new StandardPricing(), _today);
        Assert.Equal(30000m, inv.TotalAmount);

        Assert.Throws<PharmacyException>(() =>
            salesSvc.CreateInvoice(_pharmacist, null, null, new[] { ((Medicine)_otcMed, 6) }, new StandardPricing(), _today));
    }

    [Fact] // TC05: Chặn bán thuốc kê đơn khi thiếu đơn (BR01)
    public void TC05_PrescriptionMedicineWithoutRx_ShouldThrow()
    {
        var (_, _, invSvc, salesSvc) = CreateSystem();
        invSvc.ReceiveBatchLot(new BatchLot("L-RX", _rxMed, _supValid, new DateOnly(2027, 8, 1), 20, 15000), _today);
        Assert.Throws<InvalidPrescriptionException>(() =>
            salesSvc.CreateInvoice(_pharmacist, _patient, null, new[] { ((Medicine)_rxMed, 2) }, new StandardPricing(), _today));
    }

    [Fact] // TC06: Chặn dùng lại đơn thuốc đã cấp phát (BR07)
    public void TC06_ReuseDispensedPrescription_ShouldThrow()
    {
        var (_, _, invSvc, salesSvc) = CreateSystem();
        invSvc.ReceiveBatchLot(new BatchLot("L-RX", _rxMed, _supValid, new DateOnly(2027, 8, 1), 20, 15000), _today);
        var rx = new Prescription("RX-10", _patient, "BS-1", _today, new DateOnly(2026, 12, 20), new[] { "RX-1" });
        salesSvc.CreateInvoice(_pharmacist, _patient, rx, new[] { ((Medicine)_rxMed, 2) }, new StandardPricing(), _today);

        Assert.Throws<InvalidPrescriptionException>(() =>
            salesSvc.CreateInvoice(_pharmacist, _patient, rx, new[] { ((Medicine)_rxMed, 2) }, new StandardPricing(), _today));
    }

    [Fact] // TC07: Chiến lược FEFO ưu tiên trừ lô hết hạn sớm hơn (BR04)
    public void TC07_FEFOStrategy_ShouldDeductEarliestExpiryFirst()
    {
        var (bRepo, _, invSvc, salesSvc) = CreateSystem();
        invSvc.ReceiveBatchLot(new BatchLot("L-LATE", _rxMed, _supValid, new DateOnly(2027, 10, 1), 20, 15000), _today);
        invSvc.ReceiveBatchLot(new BatchLot("L-EARLY", _rxMed, _supValid, new DateOnly(2027, 3, 1), 10, 15000), _today);
        var rx = new Prescription("RX-FEFO", _patient, "BS-1", _today, new DateOnly(2026, 12, 20), new[] { "RX-1" });

        var inv = salesSvc.CreateInvoice(_pharmacist, _patient, rx, new[] { ((Medicine)_rxMed, 15) }, new StandardPricing(), _today);
        Assert.Equal(BatchStatus.Depleted, bRepo.FindByBatchNumber("L-EARLY")?.Status);
        Assert.Equal(15, bRepo.FindByBatchNumber("L-LATE")?.QuantityAvailable);
        Assert.Equal(2, inv.Items.Count);
    }

    [Fact] // TC08: Observer tự động cách ly lô quá hạn khi quét kho (BR06)
    public void TC08_ExpiryObserver_ShouldAutoQuarantineExpiredBatch()
    {
        var (bRepo, _, invSvc, _) = CreateSystem();
        bRepo.Save(new BatchLot("L-OLD", _otcMed, _supValid, new DateOnly(2026, 12, 1), 10, 7000));
        bRepo.Save(new BatchLot("L-NEAR", _otcMed, _supValid, new DateOnly(2026, 12, 25), 10, 7000));

        int alerts = invSvc.ScanExpiringBatches(_today);
        Assert.Equal(2, alerts);
        Assert.Equal(BatchStatus.Quarantined, bRepo.FindByBatchNumber("L-OLD")?.Status);
        Assert.Equal(BatchStatus.NearExpiry, bRepo.FindByBatchNumber("L-NEAR")?.Status);
    }

    [Fact] // TC09: Chặn bán lô bị cách ly & truy xuất hóa đơn theo lô (BR03, BR08)
    public void TC09_QuarantinedBatch_CannotBeSoldAndCanBeTraced()
    {
        var (_, iRepo, invSvc, salesSvc) = CreateSystem();
        invSvc.ReceiveBatchLot(new BatchLot("L-Q", _otcMed, _supValid, new DateOnly(2027, 8, 1), 10, 7000), _today);
        salesSvc.CreateInvoice(_pharmacist, null, null, new[] { ((Medicine)_otcMed, 2) }, new StandardPricing(), _today);
        invSvc.QuarantineBatch("L-Q");

        Assert.Single(iRepo.FindByBatchNumber("L-Q"));
        Assert.Throws<InsufficientStockException>(() =>
            salesSvc.CreateInvoice(_pharmacist, null, null, new[] { ((Medicine)_otcMed, 1) }, new StandardPricing(), _today));
    }

    [Fact] // TC10: Chiến lược tính giá BHYT giảm 80% (PricingStrategy)
    public void TC10_InsurancePricing_ShouldApplyCoverageDiscount()
    {
        var (_, _, invSvc, salesSvc) = CreateSystem();
        invSvc.ReceiveBatchLot(new BatchLot("L-INS", _otcMed, _supValid, new DateOnly(2027, 8, 1), 10, 7000), _today);
        var inv = salesSvc.CreateInvoice(_pharmacist, _patient, null, new[] { ((Medicine)_otcMed, 5) }, new InsurancePricing(0.80), _today);
        Assert.Equal(10000m, inv.TotalAmount);
    }
}