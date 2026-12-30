// WMI objects made in one thread and used in another. AI-assisted (Claude), original code.
using System; using System.IO; using System.Management; using System.Threading;
class P {
 static void Try(string w, Action a) { try { a(); Console.WriteLine("ok   " + w); } catch (Exception e) { Console.WriteLine("FAIL {0}: {1} {2:x8} {3}", w, e.GetType().Name, e.HResult, e.Message.Split('\n')[0].Trim()); } }
 static void In(ApartmentState s, Action a) { var t = new Thread(() => a()); t.SetApartmentState(s); t.Start(); t.Join(); }
 static void Main() { ApartmentState M = ApartmentState.MTA, S = ApartmentState.STA;
  foreach (var p in new[]{new[]{M,S}, new[]{S,M}, new[]{S,S}, new[]{M,M}}) {
   string n = p[0] + " -> " + p[1] + " "; var scope = new ManagementScope(@"\\.\root\cimv2"); ManagementObjectSearcher q = null; ManagementObjectCollection c = null; ManagementObject o = null, k = null;
   var hold = new ManualResetEvent(false); var made = new ManualResetEvent(false);
   var t = new Thread(() => { Try(n + "make", () => { scope.Connect(); q = new ManagementObjectSearcher(scope, new ObjectQuery("SELECT FreeSpace,Caption FROM Win32_LogicalDisk")); c = q.Get(); k = new ManagementObject("Win32_LogicalDisk.DeviceID=\"C:\""); k.Get(); foreach (ManagementObject x in q.Get()) { o = x; break; } }); made.Set(); while (!hold.WaitOne(20)) {} });
   t.SetApartmentState(p[0]); t.Start(); made.WaitOne();
   In(p[1], () => { Try(n + "scope", () => { foreach (ManagementObject x in new ManagementObjectSearcher(scope, new ObjectQuery("SELECT Caption FROM Win32_Processor")).Get()) ; }); Try(n + "searcher", () => { foreach (ManagementObject x in q.Get()) ; }); Try(n + "collection", () => { foreach (ManagementObject x in c) ; }); Try(n + "object", () => { var v = o["FreeSpace"]; }); Try(n + "object get", () => k.Get()); });
   hold.Set(); t.Join(); }
 } }
