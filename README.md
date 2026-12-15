"# Quan-li-nha-thuoc-MI4090-20261-174373" 
"# Quan-li-nha-thuoc-MI4090-20261-174373" 

pharmacy-management-cpp/
├── CMakeLists.txt                        # Cấu hình biên dịch C++17, tạo file thực thi & CTest
├── config/
│   └── app.conf                          # Thông số cấu hình ngoài (không gán cứng đường dẫn)
├── data/
│   └── batches.csv                       # Dữ liệu mẫu các lô thuốc (bình thường, cận hạn, quá hạn)
├── include/                              # Tách rõ 4 tầng kiến trúc trong thư mục Header
│   ├── config/
│   │   └── AppConfig.hpp                 # Đọc cấu hình từ config/app.conf
│   ├── exception/
│   │   └── PharmacyExceptions.hpp        # Hệ thống ngoại lệ phân cấp kế thừa std::runtime_error
│   ├── domain/
│   │   ├── model/
│   │   │   ├── Date.hpp                  # Xử lý ngày chuẩn YYYY-MM-DD (không phụ thuộc múi giờ)
│   │   │   ├── Medicine.hpp              # Medicine (abstract), PrescriptionMedicine, OTCMedicine
│   │   │   ├── Supplier.hpp              # Nhà cung cấp & trạng thái giấy phép
│   │   │   ├── BatchLot.hpp              # BatchStatus & BatchLot (BR03, BR06)
│   │   │   ├── Actors.hpp                # Patient & Pharmacist
│   │   │   ├── Prescription.hpp          # Đơn thuốc bác sĩ (BR01, BR07)
│   │   │   └── SalesInvoice.hpp          # InvoiceItem, SalesInvoice & Builder (BR08)
│   │   ├── observer/
│   │   │   └── ExpiryObserver.hpp        # Observer Pattern: AlertEvent, Manager, Console & AutoQuarantine
│   │   └── strategy/
│   │       ├── StockAllocationStrategy.hpp # Strategy xuất kho: FEFOStrategy, FIFOStrategy (BR04)
│   │       └── PricingStrategy.hpp         # Strategy tính giá: StandardPricing, InsurancePricing
│   ├── repository/
│   │   ├── Repositories.hpp              # Interface BatchRepository & InvoiceRepository (DIP)
│   │   └── CsvBatchRepository.hpp        # Lưu trữ lô thuốc qua file CSV
│   ├── service/
│   │   ├── InventoryService.hpp          # Điều phối UC nhập lô, FEFO, quét hạn dùng, cách ly
│   │   └── SalesService.hpp              # Điều phối UC bán thuốc & phát hành hóa đơn
│   └── ui/
│       ├── PharmacyController.hpp        # Bắt try-catch an toàn, tách ranh giới UI và Service
│       └── ConsoleUI.hpp                 # Giao diện dòng lệnh nhập/xuất dữ liệu
├── src/
│   ├── main.cpp                          # Khởi tạo phụ thuộc (DI) và chạy chương trình
│   ├── service/
│   │   ├── InventoryService.cpp
│   │   └── SalesService.cpp
│   └── ui/
│       └── ConsoleUI.cpp
└── tests/
    └── PharmacyTests.cpp                 # 10 Test Cases kiểm thử toàn bộ BR01–BR08 & Patterns