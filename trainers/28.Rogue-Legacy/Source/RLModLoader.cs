using System;
using System.IO;
using System.Reflection;
using System.Threading;

[assembly: AssemblyVersion("1.0.0.0")]

namespace RLModLoader
{
    public sealed class BootstrapManager : AppDomainManager
    {
        private static int _modsLoaded;
        private static string _gameRoot;
        private static string _modsDir;
        private static string _coreDir;
        private static string _logPath;

        public override void InitializeNewDomain(AppDomainSetup appDomainInfo)
        {
            base.InitializeNewDomain(appDomainInfo);
            try
            {
                _gameRoot = AppDomain.CurrentDomain.BaseDirectory;
                _modsDir = Path.Combine(_gameRoot, "Mods");
                _coreDir = Path.Combine(_modsDir, "Core");
                _logPath = Path.Combine(_modsDir, "RLModLoader.log");
                if (!Directory.Exists(_modsDir))
                    Directory.CreateDirectory(_modsDir);

                File.WriteAllText(_logPath,
                    "[RLModLoader] InitializeNewDomain at " + DateTime.Now.ToString("yyyy-MM-dd HH:mm:ss") +
                    " | BaseDir=" + _gameRoot + Environment.NewLine);

                AppDomain.CurrentDomain.AssemblyResolve += OnAssemblyResolve;
                AppDomain.CurrentDomain.AssemblyLoad += OnAssemblyLoad;
            }
            catch (Exception ex)
            {
                SafeLog("[RLModLoader] Init error: " + ex);
            }
        }

        private static Assembly OnAssemblyResolve(object sender, ResolveEventArgs args)
        {
            try
            {
                string simpleName = new AssemblyName(args.Name).Name;
                string[] candidates = new string[]
                {
                    Path.Combine(_coreDir, simpleName + ".dll"),
                    Path.Combine(_modsDir, simpleName + ".dll"),
                    Path.Combine(_gameRoot, simpleName + ".dll"),
                    Path.Combine(_gameRoot, simpleName + ".exe")
                };
                for (int i = 0; i < candidates.Length; i++)
                {
                    if (File.Exists(candidates[i]))
                        return Assembly.LoadFrom(candidates[i]);
                }
            }
            catch (Exception ex)
            {
                SafeLog("[RLModLoader] AssemblyResolve error for " + args.Name + ": " + ex.Message);
            }
            return null;
        }

        private static void OnAssemblyLoad(object sender, AssemblyLoadEventArgs args)
        {
            try
            {
                string name = args.LoadedAssembly.GetName().Name;
                if (string.Equals(name, "FNA", StringComparison.OrdinalIgnoreCase) ||
                    string.Equals(name, "DS2DEngine", StringComparison.OrdinalIgnoreCase))
                {
                    LoadModsOnce("TriggerAssembly=" + name);
                }
            }
            catch (Exception ex)
            {
                SafeLog("[RLModLoader] OnAssemblyLoad error: " + ex);
            }
        }

        public static void LoadModsOnce(string reason)
        {
            if (Interlocked.Exchange(ref _modsLoaded, 1) != 0)
                return;

            SafeLog("[RLModLoader] LoadModsOnce (" + reason + ")");
            if (!Directory.Exists(_modsDir))
            {
                SafeLog("[RLModLoader] No Mods folder.");
                return;
            }

            string[] files = Directory.GetFiles(_modsDir, "*.dll");
            Array.Sort(files, StringComparer.OrdinalIgnoreCase);
            SafeLog("[RLModLoader] Found " + files.Length + " mod DLL(s).");

            for (int i = 0; i < files.Length; i++)
            {
                string path = files[i];
                try
                {
                    Assembly asm = Assembly.LoadFrom(path);
                    bool invoked = false;
                    Type[] types = asm.GetTypes();
                    for (int t = 0; t < types.Length; t++)
                    {
                        Type tp = types[t];
                        if (!tp.IsPublic) continue;
                        MethodInfo init = tp.GetMethod("Init", BindingFlags.Public | BindingFlags.Static, null, Type.EmptyTypes, null);
                        if (init != null)
                        {
                            SafeLog("[RLModLoader] Invoking " + tp.FullName + ".Init() from " + Path.GetFileName(path));
                            init.Invoke(null, null);
                            invoked = true;
                        }
                    }
                    if (!invoked)
                        SafeLog("[RLModLoader] Loaded " + Path.GetFileName(path) + " (no public static Init() found)");
                }
                catch (Exception ex)
                {
                    SafeLog("[RLModLoader] ERROR loading " + Path.GetFileName(path) + ": " + ex);
                }
            }
        }

        private static void SafeLog(string line)
        {
            try
            {
                if (!string.IsNullOrEmpty(_logPath))
                    File.AppendAllText(_logPath, line + Environment.NewLine);
            }
            catch { }
        }
    }
}
