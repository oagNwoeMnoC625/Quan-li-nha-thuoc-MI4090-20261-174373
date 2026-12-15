// Domain/Strategy/PricingStrategy.cs
using QuanLyNhaThuoc.Domain.Models;

namespace QuanLyNhaThuoc.Domain.Strategy;

public interface IPricingStrategy
{
    decimal CalculateTotal(IReadOnlyList<InvoiceItem> items);
}

public class StandardPricing : IPricingStrategy
{
    public decimal CalculateTotal(IReadOnlyList<InvoiceItem> items) => items.Sum(i => i.SubTotal);
}

public class InsurancePricing : IPricingStrategy
{
    private readonly decimal _coverageRate;

    public InsurancePricing(double coverageRate)
    {
        _coverageRate = (decimal)Math.Clamp(coverageRate, 0.0, 1.0);
    }

    public decimal CalculateTotal(IReadOnlyList<InvoiceItem> items) =>
        items.Sum(i => i.SubTotal) * (1m - _coverageRate);
}