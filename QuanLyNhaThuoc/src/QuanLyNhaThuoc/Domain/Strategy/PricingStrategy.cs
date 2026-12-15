// Domain/Strategy/PricingStrategy.cs
using System.Globalization;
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
        var clampedRate = Math.Clamp(coverageRate, 0.0, 1.0);
        _coverageRate = decimal.Parse(clampedRate.ToString("R", CultureInfo.InvariantCulture), CultureInfo.InvariantCulture);
    }

    public InsurancePricing(decimal coverageRate)
    {
        _coverageRate = Math.Clamp(coverageRate, 0m, 1m);
    }

    public decimal CalculateTotal(IReadOnlyList<InvoiceItem> items) =>
        decimal.Round(items.Sum(i => i.SubTotal) * (1m - _coverageRate), 2);
}