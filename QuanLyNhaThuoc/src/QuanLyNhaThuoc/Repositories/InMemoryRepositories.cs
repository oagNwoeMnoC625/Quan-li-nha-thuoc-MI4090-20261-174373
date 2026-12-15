// Repositories/InMemoryRepositories.cs
using QuanLyNhaThuoc.Domain.Models;

namespace QuanLyNhaThuoc.Repositories;

public class InMemoryBatchRepository : IBatchRepository
{
    private readonly Dictionary<string, BatchLot> _storage = new(StringComparer.OrdinalIgnoreCase);

    public void Save(BatchLot lot) => _storage[lot.BatchNumber] = lot;
    public BatchLot? FindByBatchNumber(string batchNumber) => _storage.GetValueOrDefault(batchNumber);
    public IReadOnlyList<BatchLot> FindByMedicineId(string medicineId) =>
        _storage.Values.Where(l => l.Medicine.MedicineId.Equals(medicineId, StringComparison.OrdinalIgnoreCase)).ToList();
    public IReadOnlyList<BatchLot> FindAll() => _storage.Values.ToList();
}

public class InMemoryInvoiceRepository : IInvoiceRepository
{
    private readonly List<SalesInvoice> _invoices = new();

    public void Save(SalesInvoice invoice) => _invoices.Add(invoice);
    public IReadOnlyList<SalesInvoice> FindByBatchNumber(string batchNumber) =>
        _invoices.Where(inv => inv.ContainsBatch(batchNumber)).ToList();
}