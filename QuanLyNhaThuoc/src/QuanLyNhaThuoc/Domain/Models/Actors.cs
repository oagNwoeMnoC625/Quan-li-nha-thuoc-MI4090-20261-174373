// Domain/Models/Actors.cs
namespace QuanLyNhaThuoc.Domain.Models;

public class Patient
{
    public string PatientId { get; }
    public string FullName { get; private set; }
    public string PhoneNumber { get; private set; }
    public string? InsuranceCode { get; private set; }
    public string AllergyNotes { get; private set; }

    public Patient(string patientId, string fullName, string phoneNumber,
                   string? insuranceCode = null, string allergyNotes = "Không")
    {
        if (string.IsNullOrWhiteSpace(patientId)) throw new ArgumentException("Mã bệnh nhân không được trống.");
        PatientId = patientId.Trim();
        FullName = fullName.Trim();
        PhoneNumber = phoneNumber.Trim();
        InsuranceCode = insuranceCode;
        AllergyNotes = allergyNotes;
    }

    public bool HasValidInsurance() => !string.IsNullOrWhiteSpace(InsuranceCode);
}

public class Pharmacist
{
    public string StaffId { get; }
    public string FullName { get; }
    public string LicenseCode { get; }

    public Pharmacist(string staffId, string fullName, string licenseCode)
    {
        StaffId = staffId;
        FullName = fullName;
        LicenseCode = licenseCode;
    }

    public string GetDisplaySignature() => $"{FullName} (CCHN: {LicenseCode})";
}