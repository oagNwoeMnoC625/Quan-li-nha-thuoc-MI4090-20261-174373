using QuanLyNhaThuoc.Domain.Strategy;
using QuanLyNhaThuoc.Exceptions;

namespace QuanLyNhaThuoc.Domain.Models;

public class InvoiceItem
{
    public BatchLot BatchLot { get; }
    public int Quantity { get; }
    public decimal UnitPrice { get; }

    public InvoiceItem(BatchLot batchLot, int quantity)
    {
        if (quantity <= 0) throw new ArgumentException("Số lượng dòng hàng phải > 0.");
        BatchLot = batchLot ?? throw new ArgumentNullException(nameof(batchLot));
        Quantity = quantity;
        UnitPrice = batchLot.Medicine.UnitPrice;
    }

    public decimal SubTotal => UnitPrice * Quantity;
}

public class SalesInvoice
{
    public string InvoiceId { get; }
    public DateTime CreatedAt { get; }
    public Pharmacist Pharmacist { get; }
    public Patient? Patient { get; }
    public Prescription? Prescription { get; }
    public IReadOnlyList<InvoiceItem> Items { get; }
    public decimal TotalAmount { get; }

    private SalesInvoice(string id, Pharmacist pharmacist, Patient? patient,
                         Prescription? rx, List<InvoiceItem> items, decimal totalAmount)
    {
        InvoiceId = id;
        CreatedAt = DateTime.Now;
        Pharmacist = pharmacist;
        Patient = patient;
        Prescription = rx;
        Items = items.AsReadOnly();
        TotalAmount = totalAmount;
    }

    public bool ContainsBatch(string batchNumber) =>
        Items.Any(i => i.BatchLot.BatchNumber.Equals(batchNumber, StringComparison.OrdinalIgnoreCase));

    public class Builder
    {
        private readonly string _invoiceId;
        private readonly Pharmacist _pharmacist;
        private Patient? _patient;
        private Prescription? _prescription;
        private IPricingStrategy _pricingStrategy = new StandardPricing();
        private readonly List<InvoiceItem> _items = new();

        public Builder(string invoiceId, Pharmacist pharmacist)
        {
            _invoiceId = invoiceId;
            _pharmacist = pharmacist;
        }

        public Builder WithPatient(Patient? patient) { _patient = patient; return this; }

        public Builder WithPrescription(Prescription? rx)
        {
            _prescription = rx;
            if (rx is not null && _patient is null) _patient = rx.Patient;
            return this;
        }

        public Builder WithPricingStrategy(IPricingStrategy strategy)
        {
            _pricingStrategy = strategy ?? throw new ArgumentNullException(nameof(strategy));
            return this;
        }

        public Builder AddItem(BatchLot lot, int quantity)
        {
            _items.Add(new InvoiceItem(lot, quantity));
            return this;
        }

        public SalesInvoice Build()
        {
            if (_items.Count == 0)
                throw new PharmacyException("Hóa đơn bắt buộc phải có ít nhất một dòng hàng.");

            _prescription?.MarkAsDispensed(); // BR07
            decimal total = _pricingStrategy.CalculateTotal(_items);
            return new SalesInvoice(_invoiceId, _pharmacist, _patient, _prescription, _items, total);
        }
    }
}