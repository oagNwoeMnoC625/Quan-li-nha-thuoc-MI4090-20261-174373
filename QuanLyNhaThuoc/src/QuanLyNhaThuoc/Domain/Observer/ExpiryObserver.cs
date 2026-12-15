using QuanLyNhaThuoc.Domain.Models;

namespace QuanLyNhaThuoc.Domain.Observer;

public record ExpiryAlertEvent(BatchLot BatchLot, AlertType AlertType, int DaysRemaining);

public interface IExpiryObserver
{
    void OnExpiryAlert(ExpiryAlertEvent alertEvent);
}

public class ExpiryAlertManager
{
    private readonly List<IExpiryObserver> _observers = new();

    public void Subscribe(IExpiryObserver observer) => _observers.Add(observer);
    public void Unsubscribe(IExpiryObserver observer) => _observers.Remove(observer);

    public void NotifyAll(ExpiryAlertEvent alertEvent)
    {
        foreach (var observer in _observers)
        {
            observer.OnExpiryAlert(alertEvent);
        }
    }
}

public class ConsoleAlertObserver : IExpiryObserver
{
    public void OnExpiryAlert(ExpiryAlertEvent e)
    {
        string level = e.AlertType == AlertType.Expired ? "HẾT HẠN" : "CẬN HẠN";
        Console.WriteLine($"[CẢNH BÁO {level}] Lô {e.BatchLot.BatchNumber} ({e.BatchLot.Medicine.Name}) | Còn {e.DaysRemaining} ngày.");
    }
}

public class AutoQuarantineObserver : IExpiryObserver
{
    public void OnExpiryAlert(ExpiryAlertEvent e)
    {
        if (e.AlertType == AlertType.Expired)
        {
            e.BatchLot.Quarantine();
        }
    }
}