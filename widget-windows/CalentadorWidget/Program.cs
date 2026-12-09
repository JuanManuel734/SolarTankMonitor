using System.Runtime.InteropServices;
using Microsoft.Windows.Widgets.Providers;

namespace CalentadorWidget;

// Punto de entrada. El panel de Widgets de Windows abre este .exe con
// -RegisterProcessAsComServer; aquí se registra la fábrica COM del proveedor
// y el proceso sigue vivo mientras haya widgets agregados.
public static class Program
{
    [DllImport("ole32.dll")]
    private static extern int CoRegisterClassObject(
        [MarshalAs(UnmanagedType.LPStruct)] Guid rclsid,
        [MarshalAs(UnmanagedType.IUnknown)] object pUnk,
        uint dwClsContext, uint flags, out uint lpdwRegister);

    [DllImport("ole32.dll")]
    private static extern int CoRevokeClassObject(uint dwRegister);

    private const uint CLSCTX_LOCAL_SERVER = 0x4;
    private const uint REGCLS_MULTIPLEUSE = 1;

    [MTAThread]
    public static void Main(string[] args)
    {
        WinRT.ComWrappersSupport.InitializeComWrappers();

        if (args.Length == 0 || args[0] != "-RegisterProcessAsComServer")
        {
            // Abierto a mano: no hay nada que mostrar.
            return;
        }

        int hr = CoRegisterClassObject(
            typeof(ProveedorCalentador).GUID,
            new FabricaProveedor<ProveedorCalentador>(),
            CLSCTX_LOCAL_SERVER, REGCLS_MULTIPLEUSE, out uint cookie);
        if (hr < 0)
            Marshal.ThrowExceptionForHR(hr);

        ProveedorCalentador.SinWidgets.WaitOne();
        CoRevokeClassObject(cookie);
    }
}

[ComImport, Guid("00000001-0000-0000-C000-000000000046"),
 InterfaceType(ComInterfaceType.InterfaceIsIUnknown)]
internal interface IClassFactory
{
    [PreserveSig]
    int CreateInstance(IntPtr pUnkOuter, ref Guid riid, out IntPtr ppvObject);

    [PreserveSig]
    int LockServer(bool fLock);
}

[ComVisible(true)]
internal sealed class FabricaProveedor<T> : IClassFactory where T : IWidgetProvider, new()
{
    private const int CLASS_E_NOAGGREGATION = unchecked((int)0x80040110);

    public int CreateInstance(IntPtr pUnkOuter, ref Guid riid, out IntPtr ppvObject)
    {
        ppvObject = IntPtr.Zero;
        if (pUnkOuter != IntPtr.Zero)
            return CLASS_E_NOAGGREGATION;

        IntPtr unk = WinRT.MarshalInspectable<IWidgetProvider>.FromManaged(new T());
        try
        {
            return Marshal.QueryInterface(unk, in riid, out ppvObject);
        }
        finally
        {
            Marshal.Release(unk);
        }
    }

    public int LockServer(bool fLock) => 0;
}
