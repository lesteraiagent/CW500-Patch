// Offline tests of the actual compiled tool. Neither the installer nor IMI is launched.
using System;
using System.IO;
using System.Reflection;
using System.Security.Cryptography;
using System.Text;

internal static class Verify
{
    const BindingFlags Static = BindingFlags.NonPublic | BindingFlags.Static;
    const string Expected = "cab4b60d750ffd3520a8ecf0ca322cce55e5b3d50653022c59881fb96f1907b0";
    const string Release = "1.6.0.0";

    static string Hash(byte[] bytes)
    {
        using (var h = SHA256.Create())
            return BitConverter.ToString(h.ComputeHash(bytes)).Replace("-", "").ToLowerInvariant();
    }

    static void Check(bool ok, string msg)
    {
        if (!ok) throw new InvalidDataException(msg);
    }

    static Type CheckTool(Assembly tool)
    {
        Check(tool.GetName().Version.ToString() == Release, "Unexpected tool version.");
        var recipe = tool.GetType("LensPair.Recipe", true);
        Check((string)recipe.GetField("Output", Static).GetRawConstantValue() == Expected,
              "Unexpected target release hash.");
        return recipe;
    }

    static string Manifest(Assembly tool)
    {
        using (var reader = new StreamReader(tool.GetManifestResourceStream("Runtime.sha256")))
            return reader.ReadToEnd().Replace("\r\n","\n");
    }

    static int Main(string[] args)
    {
        try
        {
            Check(args.Length >= 1 && args.Length <= 3,
                  "Expected tool path, optional original EXE path and optional local private build.");
            var tool = Assembly.LoadFile(Path.GetFullPath(args[0]));
            var recipe = CheckTool(tool);
            recipe.GetMethod("CheckBuild", Static).Invoke(null, null);
            // Construct the installer to validate its real resource parser. No install call.
            var installer = tool.GetType("LensPair.Installer", true);
            var previous = installer.GetMethod("Previous", Static);
            foreach (string image in new[] {
                "e5ceb6f69185cde42462bf39d7a9901de1b90f5db9d0d2ddad5f56b691a23da7",
                "eeaf6ae1af2846194323c578025d2f850d346fe1e6abcabe1132ca97c4159748",
                "e14186af53a024f467d84d0474eb00a1cebf5176562d333859973b28ccdcb279" })
                Check((bool)previous.Invoke(null, new object[] { image }), "Missing supported upgrade image.");
            Check(!(bool)previous.Invoke(null, new object[] { new string('0',64) }), "Unexpected upgrade image accepted.");
            string here = Path.GetDirectoryName(tool.Location);
            Activator.CreateInstance(installer, BindingFlags.NonPublic | BindingFlags.Instance, null,
                                     new object[] { here, here }, null);
            Console.WriteLine("PASS  adapter, relocations and 559-entry runtime manifest");

            var apply = recipe.GetMethod("Apply", Static);
            bool refused = false;
            try { apply.Invoke(null, new object[] { new byte[9245512] }); }
            catch (TargetInvocationException ex)
            {
                if (!(ex.InnerException is InvalidDataException)) throw;
                refused = true;
            }
            Check(refused, "Wrong original was accepted.");
            var prepare = tool.GetType("LensPair.Profile", true).GetMethod("Prepare", Static);
            bool invalid = false;
            try { prepare.Invoke(null, new object[] { Encoding.UTF8.GetBytes("{\"devices\":[]}") }); }
            catch (TargetInvocationException ex)
            {
                if (!(ex.InnerException is InvalidDataException)) throw;
                invalid = true;
            }
            Check(invalid, "Empty device profile was accepted.");
            Console.WriteLine("PASS  rejected wrong original and empty profile");

            if (args.Length == 1)
            {
                Console.WriteLine("SKIP  no original specified. No camera or playback test was run.");
                return 0;
            }
            string original = Path.GetFullPath(args[1]);
            Check(new FileInfo(original).Length == 9245512, "Unexpected original file length.");
            byte[] input = File.ReadAllBytes(original);
            string before = Hash(input);
            var app = (byte[])apply.Invoke(null, new object[] { input });
            Check(Hash(app) == Expected, "Output differs from the reference release.");
            Check(Hash(input) == before && Hash(File.ReadAllBytes(original)) == before, "Original changed.");
            string dir = Path.GetDirectoryName(original);
            using (var reader = new StreamReader(tool.GetManifestResourceStream("Runtime.sha256")))
            {
                string line;
                while ((line = reader.ReadLine()) != null)
                {
                    string file = Path.Combine(dir, line.Substring(66));
                    Check(Hash(File.ReadAllBytes(file)) == line.Substring(0,64), "Component mismatch: " + line.Substring(66));
                }
            }
            byte[] profile = File.ReadAllBytes(Path.Combine(dir, "device_profile.dll"));
            var prepared = (byte[])prepare.Invoke(null, new object[] { profile });
            var again = (byte[])prepare.Invoke(null, new object[] { prepared });
            Check(Hash(prepared) == Hash(again), "Profile was not stable on second pass.");
            Console.WriteLine("PASS  original unchanged, 559 matching components, profile verified");
            Console.WriteLine("PASS  in-memory 1.6 test SHA-256 " + Expected);
            if (args.Length == 3)
            {
                // Optional cross-build check. Only load a trusted, locally built tool.
                var other = Assembly.LoadFile(Path.GetFullPath(args[2]));
                var otherRecipe = CheckTool(other);
                Check(otherRecipe.GetMethod("CheckBuild", Static) == null &&
                      other.GetManifestResourceStream("cw500.obj") == null,
                      "Expected the private build, not another source build.");
                Check(Manifest(tool) == Manifest(other), "Runtime catalog mismatch.");
                var second = (byte[])otherRecipe.GetMethod("Apply", Static).Invoke(null, new object[] { input });
                Check(Hash(second) == Expected, "Private build output mismatch.");
                var prepareOther = other.GetType("LensPair.Profile", true).GetMethod("Prepare", Static);
                var otherProfile = (byte[])prepareOther.Invoke(null, new object[] { profile });
                Check(Hash(prepared) == Hash(otherProfile), "Profile output mismatch.");
                Check(Hash(input) == before && Hash(File.ReadAllBytes(original)) == before, "Original changed.");
                Console.WriteLine("PASS  source and private builds match for EXE, profile and runtime catalog");
            }
            Console.WriteLine("No files installed. Live streams and playback require a separate device test.");
            return 0;
        }
        catch (Exception e)
        {
            Console.Error.WriteLine("FAIL  " + e.GetBaseException().Message);
            return 1;
        }
    }
}
