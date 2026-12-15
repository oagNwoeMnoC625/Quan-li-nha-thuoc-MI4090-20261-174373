// Domain/Models/Supplier.cs
namespace QuanLyNhaThuoc.Domain.Models;

public class Supplier
{
    public string SupplierId { get; }
    public string Name { get; private set; }
    public string LicenseNumber { get; private set; }
    public string ContactPhone { get; private set; }
    public bool IsLicenseActive { get; private set; }

    public Supplier(string supplierId, string name, string licenseNumber,
                    string contactPhone, bool isLicenseActive = true)
    {
        if (string.IsNullOrWhiteSpace(supplierId)) throw new ArgumentException("Mã NCC không được trống.");
        SupplierId = supplierId.Trim();
        Name = name.Trim();
        LicenseNumber = licenseNumber.Trim();
        ContactPhone = contactPhone.Trim();
        IsLicenseActive = isLicenseActive;
    }

    public void SetLicenseActive(bool active) => IsLicenseActive = active;
}