using QuanLyNhaThuoc.Exceptions;

namespace QuanLyNhaThuoc.Domain.Models;

public class Prescription
{
    private readonly HashSet<string> _prescribedMedIds;

    public string PrescriptionId { get; }
    public Patient Patient { get; }
    public string DoctorLicense { get; }
    public DateOnly IssuedDate { get; }
    public DateOnly ValidUntil { get; }
    public bool IsDispensed { get; private set; }

    public Prescription(string prescriptionId, Patient patient, string doctorLicense,
                        DateOnly issuedDate, DateOnly validUntil, IEnumerable<string> medIds)
    {
        if (validUntil < issuedDate)
            throw new ArgumentException("Ngày hết hạn đơn không được trước ngày kê đơn.");

        PrescriptionId = prescriptionId.Trim();
        Patient = patient ?? throw new ArgumentNullException(nameof(patient));
        DoctorLicense = doctorLicense ?? string.Empty;
        IssuedDate = issuedDate;
        ValidUntil = validUntil;
        _prescribedMedIds = new HashSet<string>(medIds);
    }

    public bool IsValid(DateOnly today) => !IsDispensed && today >= IssuedDate && today <= ValidUntil;
    public bool HasValidDoctorLicense() => !string.IsNullOrWhiteSpace(DoctorLicense);
    public bool ContainsMedicine(string medicineId) => _prescribedMedIds.Contains(medicineId);

    public void MarkAsDispensed()
    {
        if (IsDispensed)
            throw new InvalidPrescriptionException($"Đơn thuốc {PrescriptionId} đã được cấp phát trước đó.");
        IsDispensed = true;
    }
}