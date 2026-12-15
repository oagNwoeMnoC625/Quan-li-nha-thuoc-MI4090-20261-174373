// Domain/Strategy/StockAllocationStrategy.cs
using QuanLyNhaThuoc.Domain.Models;
using QuanLyNhaThuoc.Exceptions;

namespace QuanLyNhaThuoc.Domain.Strategy;

public interface IStockAllocationStrategy
{
    IReadOnlyList<(BatchLot Lot, int Quantity)> Allocate(IEnumerable<BatchLot> lots, int requestedQty, DateOnly today);
}

public class FEFOStrategy : IStockAllocationStrategy
{
    public IReadOnlyList<(BatchLot Lot, int Quantity)> Allocate(IEnumerable<BatchLot> lots, int requestedQty, DateOnly today)
    {
        var eligible = lots
            .Where(l => l.IsSellable(today))
            .OrderBy(l => l.ExpiryDate)
            .ToList();

        var plan = new List<(BatchLot, int)>();
        int remaining = requestedQty;

        foreach (var lot in eligible)
        {
            if (remaining == 0) break;
            int take = Math.Min(lot.QuantityAvailable, remaining);
            plan.Add((lot, take));
            remaining -= take;
        }

        if (remaining > 0)
            throw new InsufficientStockException($"Không đủ tồn kho khả dụng (thiếu {remaining} đơn vị).");

        return plan;
    }
}