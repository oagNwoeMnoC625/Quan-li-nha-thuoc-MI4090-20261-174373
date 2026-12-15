namespace QuanLyNhaThuoc.Exceptions;

public class PharmacyException : Exception
{
    public PharmacyException(string message) : base(message) { }
    public PharmacyException(string message, Exception inner) : base(message, inner) { }
}

public class InvalidPrescriptionException : PharmacyException
{
    public InvalidPrescriptionException(string message) : base(message) { }
}

public class InsufficientStockException : PharmacyException
{
    public InsufficientStockException(string message) : base(message) { }
}

public class DataStorageException : PharmacyException
{
    public DataStorageException(string message, Exception? inner = null)
        : base(message, inner ?? new Exception(message)) { }
}