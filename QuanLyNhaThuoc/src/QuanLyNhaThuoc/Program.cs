// Program.cs
using System.Text;
using QuanLyNhaThuoc.Config;
using QuanLyNhaThuoc.Domain.Models;
using QuanLyNhaThuoc.Domain.Observer;
using QuanLyNhaThuoc.Domain.Strategy;
using QuanLyNhaThuoc.Repositories;
using QuanLyNhaThuoc.Services;
using QuanLyNhaThuoc.UI;

Console.OutputEncoding = Encoding.UTF8;
Console.InputEncoding = Encoding.UTF8;

var config = AppConfig.Load();
var batchRepo = new InMemoryBatchRepository();
var invoiceRepo = new InMemoryInvoiceRepository();
var alertManager = new ExpiryAlertManager();
alertManager.Subscribe(new ConsoleAlertObserver());
alertManager.Subscribe(new AutoQuarantineObserver());

var inventoryService = new InventoryService(batchRepo, new FEFOStrategy(), alertManager, config);
var salesService = new SalesService(inventoryService, invoiceRepo);
var pharmacist = new Pharmacist("DS-01", "Nguyễn Văn An", "CCHN-9981");
var controller = new PharmacyController(inventoryService, salesService, batchRepo, invoiceRepo, config, pharmacist);

// Nạp dữ liệu mẫu khởi động
var today = new DateOnly(2026, 12, 16);
var sup = new Supplier("SUP-01", "Dược Hậu Giang", "GDP-2026", "0292-3891433", true);
var rxMed = new PrescriptionMedicine("MED-RX01", "Augmentin 625mg", "Amoxicillin", 25000, 10);
var otcMed = new OTCMedicine("MED-OTC01", "Panadol Extra", "Paracetamol", 15000, 20, 10);
var patient = new Patient("BN-01", "Trần Thị Bình", "0901234567", "BHYT-HN01");

controller.RegisterSupplier(sup);
controller.RegisterMedicine(rxMed);
controller.RegisterMedicine(otcMed);
controller.RegisterPatient(patient);

inventoryService.ReceiveBatchLot(new BatchLot("LOT-A", rxMed, sup, new DateOnly(2027, 3, 1), 10, 18000), today);
inventoryService.ReceiveBatchLot(new BatchLot("LOT-B", rxMed, sup, new DateOnly(2027, 9, 1), 25, 18000), today);
batchRepo.Save(new BatchLot("LOT-EXP", otcMed, sup, new DateOnly(2026, 12, 10), 5, 10000));
batchRepo.Save(new BatchLot("LOT-NEAR", otcMed, sup, new DateOnly(2026, 12, 28), 12, 10000));

new ConsoleUI(controller, today).Start();