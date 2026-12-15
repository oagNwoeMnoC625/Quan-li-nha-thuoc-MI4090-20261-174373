// Repositories/IRepositories.cs
using QuanLyNhaThuoc.Domain.Models;

namespace QuanLyNhaThuoc.Repositories;

public interface IBatchRepository
{
    void Save(BatchLot lot);
    BatchLot? FindByBatchNumber(string batchNumber);
    IReadOnlyList<BatchLot> FindByMedicineId(string medicineId);
    IReadOnlyList<BatchLot> FindAll();
}

public interface IInvoiceRepository
{
    void Save(SalesInvoice invoice);
    IReadOnlyList<SalesInvoice> FindByBatchNumber(string batchNumber);
}