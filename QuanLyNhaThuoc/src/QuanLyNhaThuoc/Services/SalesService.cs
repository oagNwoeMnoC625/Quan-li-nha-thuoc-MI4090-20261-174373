// Services/SalesService.cs
using QuanLyNhaThuoc.Domain.Models;
using QuanLyNhaThuoc.Domain.Strategy;
using QuanLyNhaThuoc.Repositories;

namespace QuanLyNhaThuoc.Services;

public class SalesService
{
    private readonly InventoryService _inventoryService;
    private readonly IInvoiceRepository _invoiceRepo;
    private int _invoiceSeq = 0;

    public SalesService(InventoryService inventoryService, IInvoiceRepository invoiceRepo)
    {
        _inventoryService = inventoryService;
        _invoiceRepo = invoiceRepo;
    }

    public SalesInvoice CreateInvoice(Pharmacist pharmacist, Patient? patient, Prescription? rx,
                                      IReadOnlyList<(Medicine Medicine, int Quantity)> cart,
                                      IPricingStrategy pricingStrategy, DateOnly today)
    {
        foreach (var (med, qty) in cart)
        {
            med.ValidateSale(rx, qty, today);
        }

        string invoiceId = $"INV-{++_invoiceSeq:D4}";
        var builder = new SalesInvoice.Builder(invoiceId, pharmacist)
            .WithPatient(patient)
            .WithPrescription(rx)
            .WithPricingStrategy(pricingStrategy);

        foreach (var (med, qty) in cart)
        {
            var plan = _inventoryService.AllocateAndDeduct(med, qty, today);
            foreach (var (lot, takeQty) in plan)
            {
                builder.AddItem(lot, takeQty);
            }
        }

        var invoice = builder.Build();
        _invoiceRepo.Save(invoice);
        return invoice;
    }
}