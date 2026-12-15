QuanLyNhaThuoc/
├── QuanLyNhaThuoc.sln
├── src/
│   └── QuanLyNhaThuoc/
│       ├── QuanLyNhaThuoc.csproj             # Cấu hình .NET Console App & copy appsettings/data
│       ├── appsettings.json                  # Cấu hình ngoài (ngưỡng cảnh báo, đường dẫn data)
│       ├── Program.cs                        # Khởi tạo phụ thuộc (DI) & khởi chạy ConsoleUI
│       ├── data/
│       │   └── batches.csv                   # Dữ liệu mẫu các lô thuốc
│       ├── Config/
│       │   └── AppConfig.cs                  # Đọc tham số từ appsettings.json (System.Text.Json)
│       ├── Exceptions/
│       │   └── PharmacyExceptions.cs         # Hệ thống ngoại lệ nghiệp vụ phân cấp
│       ├── Domain/                           # Tầng 3: Mô hình miền & Design Patterns (độc lập)
│       │   ├── Models/
│       │   │   ├── Medicine.cs               # Medicine (abstract), PrescriptionMedicine, OTCMedicine
│       │   │   ├── Supplier.cs               # Nhà cung cấp & trạng thái giấy phép
│       │   │   ├── BatchLot.cs               # BatchStatus, AlertType & BatchLot (BR03, BR06)
│       │   │   ├── Actors.cs                 # Patient & Pharmacist
│       │   │   ├── Prescription.cs           # Đơn thuốc bác sĩ (BR01, BR07)
│       │   │   └── SalesInvoice.cs           # InvoiceItem, SalesInvoice & Builder (BR08)
│       │   ├── Observer/
│       │   │   └── ExpiryObserver.cs         # Observer Pattern: Event, Manager, Console & AutoQuarantine
│       │   └── Strategy/
│       │       ├── StockAllocationStrategy.cs # Strategy xuất kho: FEFOStrategy, FIFOStrategy (BR04)
│       │       └── PricingStrategy.cs         # Strategy tính giá: StandardPricing, InsurancePricing
│       ├── Repositories/                     # Tầng 4: Giao diện lưu trữ (DIP) & hiện thực
│       │   ├── IRepositories.cs              # IBatchRepository, IInvoiceRepository
│       │   └── InMemoryRepositories.cs       # Lưu trữ bộ nhớ / mở rộng đọc-ghi CSV
│       ├── Services/                         # Tầng 2: Điều phối Use-Case
│       │   ├── InventoryService.cs           # Nhập lô (BR05), FEFO, quét hạn dùng, cách ly
│       │   └── SalesService.cs               # Bán thuốc & lập hóa đơn
│       └── UI/                               # Tầng 1: Tách biệt giao diện & xử lý ngoại lệ
│           ├── PharmacyController.cs         # Bắt try-catch an toàn, trả về ActionResult
│           └── ConsoleUI.cs                  # Menu dòng lệnh & nhập liệu an toàn
└── tests/
    └── QuanLyNhaThuoc.Tests/
        ├── QuanLyNhaThuoc.Tests.csproj       # Dự án kiểm thử xUnit
        └── PharmacySystemTests.cs            # 10 Test Cases bao phủ BR01–BR08 & Patterns
