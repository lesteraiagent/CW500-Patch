using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Linq;
using System.Reflection;
using System.Runtime.InteropServices;
using System.Security.Cryptography;
using System.Text;
using System.Text.RegularExpressions;
using System.Web.Script.Serialization;
using Microsoft.Win32;

namespace LensPair
{
    internal static class Digest
    {
        private static string Hex(byte[] b) { return BitConverter.ToString(b).Replace("-", "").ToLowerInvariant(); }
        internal static string Of(byte[] b) { using(var h = SHA256.Create()) return Hex(h.ComputeHash(b)); }
        internal static string FileAt(string f)
        {
            using(var h = SHA256.Create())
            using(var input = File.OpenRead(f)) return Hex(h.ComputeHash(input));
        }
    }

    // Writes only below a private, per-user directory and to one new shortcut.
    // No client credentials, registry writes, hosts edits, services or background tasks.
    internal sealed class Installer
    {
        internal const string App = "IMI Camera.exe";
        internal const string Folder = "CW500-LensPair-1792";
        internal const string Shortcut = "CW500 雙攝監看（補丁版）.lnk";
        private const string Receipt = ".cw500-owner-v1";
        private const string Format = "CW500-PATCH-1|";
        private const string V13 = "e5ceb6f69185cde42462bf39d7a9901de1b90f5db9d0d2ddad5f56b691a23da7";
        private const string V14 = "eeaf6ae1af2846194323c578025d2f850d346fe1e6abcabe1132ca97c4159748";
        private const string V15 = "e14186af53a024f467d84d0474eb00a1cebf5176562d333859973b28ccdcb279";
        private static bool Previous(string hash) { return hash==V13 || hash==V14 || hash==V15; }
        private const string ProfileName = "device_profile.dll";
        private static readonly string[] Settings = {
            ProfileName, "p2p_type.dll", "country.dll", "lang.dll", "config.dll", "setting.ini" };
        private readonly Dictionary<string,string> catalog = new Dictionary<string,string>(StringComparer.OrdinalIgnoreCase);
        internal readonly string Home, Link;
        private readonly string stage, pending;
        internal Installer(string parent, string desktop)
        {
            if (String.IsNullOrWhiteSpace(parent) || String.IsNullOrWhiteSpace(desktop)
                || !Directory.Exists(parent) || !Directory.Exists(desktop))
                throw new IOException("無法找到本機應用程式資料夾或桌面。");
            Home = Path.Combine(Path.GetFullPath(parent), Folder);
            Link = Path.Combine(Path.GetFullPath(desktop), Shortcut);
            stage = Home + ".building";
            pending = Home + ".removing";
            using (var reader = new StreamReader(typeof(Installer).Assembly.GetManifestResourceStream("Runtime.sha256")))
            {
                string line;
                while ((line = reader.ReadLine()) != null)
                {
                    string rel = line.Substring(66);
                    if (rel.Contains("..") || Path.IsPathRooted(rel) || rel.IndexOf(':') >= 0)
                        throw new InvalidDataException("相對路徑錯誤。");
                    catalog.Add(rel, line.Substring(0,64));
                }
            }
            if(catalog.Count != 559) throw new InvalidDataException("元件清單不完整。");
        }

        internal static string Detect()
        {
            var dirs = new List<string>();
            foreach (var hive in new[] { RegistryHive.LocalMachine, RegistryHive.CurrentUser })
            foreach (var view in new[] { RegistryView.Registry32, RegistryView.Registry64 })
            {
                try
                {
                    using(var key=RegistryKey.OpenBaseKey(hive,view))
                    using(var main=key.OpenSubKey(@"SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall"))
                    {
                        if(main==null) continue;
                        foreach(string id in main.GetSubKeyNames())
                        using(var sub=main.OpenSubKey(id))
                        {
                            if(sub==null || !Convert.ToString(sub.GetValue("DisplayName")).StartsWith("IMI Camera", StringComparison.OrdinalIgnoreCase)) continue;
                            dirs.Add(Convert.ToString(sub.GetValue("InstallLocation")));
                            dirs.Add(Convert.ToString(sub.GetValue("Inno Setup: App Path")));
                        }
                    }
                } catch (System.Security.SecurityException) {} catch(UnauthorizedAccessException) {} catch(IOException) {}
            }
            foreach (var id in new[] { Environment.SpecialFolder.ProgramFilesX86, Environment.SpecialFolder.ProgramFiles })
                dirs.Add(Path.Combine(Environment.GetFolderPath(id), "IMI", "IMI Camera"));
            return dirs.FirstOrDefault(d=>!String.IsNullOrEmpty(d) && Path.IsPathRooted(d) && File.Exists(Path.Combine(d,App))) ?? "";
        }

        private static bool Present(string p)
        {
            try {
                if ((File.GetAttributes(p) & FileAttributes.ReparsePoint) != 0)
                    throw new IOException("發現連結或重新解析點，已停止並保留現場。" + Environment.NewLine + p);
                return true;
            } catch(FileNotFoundException) {return false;} catch(DirectoryNotFoundException) {return false;}
        }
        private static string Child(string dir,string rel)
        {
            string f=dir;
            foreach(string token in rel.Split('\\')) {
                if(token.Length==0 || token==".." || token=="." || token.IndexOfAny(Path.GetInvalidFileNameChars())>=0)
                    throw new InvalidDataException("檔案名稱異常。");
                f=Path.Combine(f,token);
                Present(f);
            }
            return f;
        }
        private static void NewFile(string path,byte[] bytes)
        {
            using(var file=new FileStream(path,FileMode.CreateNew,FileAccess.Write,FileShare.None))
            {
                file.Write(bytes,0,bytes.Length); file.Flush(true);
            }
        }
        private static void NewLink(string path,string targetRoot,string description)
        {
            object shell=null, shortcut=null;
            try {
                shell=Activator.CreateInstance(Type.GetTypeFromProgID("WScript.Shell",true));
                shortcut=((dynamic)shell).CreateShortcut(path);
                ((dynamic)shortcut).TargetPath=Path.Combine(targetRoot,App);
                ((dynamic)shortcut).WorkingDirectory=targetRoot;
                ((dynamic)shortcut).Description=description;
                ((dynamic)shortcut).Save();
            } finally {
                if(shortcut!=null) Marshal.FinalReleaseComObject(shortcut);
                if(shell!=null) Marshal.FinalReleaseComObject(shell);
            }
        }
        private static bool Ours(string path,string root,string id)
        {
            if(!Present(path) || !File.Exists(path)) return false;
            object shell=null, shortcut=null;
            try {
                shell=Activator.CreateInstance(Type.GetTypeFromProgID("WScript.Shell",true));
                shortcut=((dynamic)shell).CreateShortcut(path);
                return (string)((dynamic)shortcut).Description==Format+id
                    && String.Equals((string)((dynamic)shortcut).TargetPath,Path.Combine(root,App),StringComparison.OrdinalIgnoreCase)
                    && String.IsNullOrEmpty((string)((dynamic)shortcut).Arguments);
            } finally {
                if(shortcut!=null) Marshal.FinalReleaseComObject(shortcut);
                if(shell!=null) Marshal.FinalReleaseComObject(shell);
            }
        }
        private static void Closed(string root)
        {
            foreach(string name in new[] {"IMI Camera","IMIClientLogin"})
            foreach(var process in Process.GetProcessesByName(name))
            using(process)
            {
                string exe="";
                try { exe=process.MainModule.FileName; }
                catch (InvalidOperationException) {continue;}
                catch (System.ComponentModel.Win32Exception) {
                    throw new IOException("請先完全結束 IMI Camera 及其登入視窗，再重試。");
                }
                if(String.Equals(Path.GetDirectoryName(exe),root,StringComparison.OrdinalIgnoreCase))
                    throw new IOException("雙攝副本仍在執行，請先完全結束後再試。");
            }
        }
        private static string Root(string dir)
        {
            if(String.IsNullOrWhiteSpace(dir) || !Path.IsPathRooted(dir)) throw new IOException("找不到原版，請選擇 IMI Camera.exe。");
            string root=Path.GetFullPath(dir).TrimEnd('\\');
            if(root.StartsWith(@"\\") || !Present(root) || !Directory.Exists(root)) throw new IOException("請使用本機的原版安裝目錄。");
            return root;
        }
        private static byte[] LocalBytes(string dir, string name, int max)
        {
            string path=Child(dir,name);
            if(!File.Exists(path))throw new FileNotFoundException("原版缺少 " + name + "，請確認安裝完整。");
            if(new FileInfo(path).Length>max)throw new InvalidDataException("檔案大小異常 " + name);
            return File.ReadAllBytes(path);
        }

        private static Dictionary<string,byte[]> Prepare(string source)
        {
            var local=new Dictionary<string,byte[]>();
            local.Add(App,Recipe.Apply(LocalBytes(source,App,12000000)));
            foreach(var item in Settings)
            {
                if(item!=ProfileName && item!="p2p_type.dll" && !Present(Child(source,item)))continue;
                var b=LocalBytes(source,item,2097152);
                if(item==ProfileName)b=Profile.Prepare(b);
                else {
                    string t=new UTF8Encoding(false,true).GetString(b).TrimStart('\uFEFF',' ','\t','\r','\n');
                    if(t.Contains("\0") || (item=="setting.ini" ? !t.StartsWith("[") :
                        (!t.StartsWith("{") || !(new JavaScriptSerializer().DeserializeObject(t) is IDictionary<string,object>))))
                        throw new InvalidDataException("原版設定檔內容異常 " + item);
                }
                local.Add(item,b);
            }
            return local;
        }

        private static byte[] Manifest(Ownership r)
        {
            var lines=new List<string>{Format+r.Id};
            lines.AddRange(r.Hashes.Select(p=>p.Value+"  "+p.Key));
            return Encoding.ASCII.GetBytes(String.Join("\n",lines));
        }

        // Replace one verified file at a time, on the same volume. The receipt
        // comes last. A restart can therefore finish a committed EXE update
        // without replacing that EXE again or touching the user's settings.
        private void ReplaceOwned(string name,string oldHash,byte[] data,string newHash)
        {
            string temp=Child(Home,".cw500-"+Guid.NewGuid().ToString("N")+".tmp");
            NewFile(temp,data);
            try {
                string dest=Child(Home,name);
                if(!Verified(temp,newHash) || !Verified(dest,oldHash))
                    throw new IOException("升級期間檔案已變動，請重新核對副本。");
                File.Replace(temp,dest,null);
                if(!Verified(dest,newHash))throw new IOException("升級後核對失敗 " + name);
            } finally {
                if(Present(temp) && Verified(temp,newHash))RemoveFile(temp);
            }
        }

        // A previous upgrade can stop after replacing the EXE and before
        // committing its receipt. Recognize only the known forward transitions.
        private static string CommittedImage(string exe,string recorded)
        {
            if(Previous(recorded) && Verified(exe,Recipe.Output))return Recipe.Output;
            if((recorded==V13 || recorded==V14) && Verified(exe,V15))return V15;
            if(recorded==V13 && Verified(exe,V14))return V14;
            return recorded;
        }

        private string Upgrade(string input,Ownership r,string receiptHash,Action<int> progress)
        {
            Closed(Home);
            string exe=Child(Home,App);
            string previous=CommittedImage(exe,r.Hashes[App]);
            if(previous!=Recipe.Output && Verified(exe,previous))
            {
                string source=SourceFolder(input);
                byte[] image=Recipe.Apply(LocalBytes(source,App,12000000));
                progress(75);
                Closed(Home);
                ReplaceOwned(App,previous,image,Recipe.Output);
            }
            if(!Verified(exe,Recipe.Output))throw new IOException("舊版主程式已有變動，未更新安裝紀錄。");
            progress(95);
            r.Hashes[App]=Recipe.Output;
            byte[] marker=Manifest(r);
            ReplaceOwned(Receipt,receiptHash,marker,Digest.Of(marker));
            return "已升級至 1.6。原有捷徑、設定及錄影均保留。";
        }

        private string SourceFolder(string input)
        {
            string source=Root(input);
            if (String.Equals(Home,source,StringComparison.OrdinalIgnoreCase)
                || source.StartsWith(Home+"\\",StringComparison.OrdinalIgnoreCase))throw new IOException("請選取原廠安裝資料夾。");
            return source;
        }

        internal string Install(string input, Action<int> progress)
        {
            if(Present(pending) || Present(stage))throw new IOException("有未完成的作業，請先按「還原」再安裝。");
            if(Present(Home)) {
                var r=ReadReceipt(Home);
                string receiptHash=Digest.FileAt(Child(Home,Receipt));
                if (Ours(Link,Home,r.Id)
                    && catalog.All(f=>Verified(Child(Home,f.Key),f.Value))
                    && Verified(Child(Home,ProfileName),r.Hashes[ProfileName]))
                {
                    if(Previous(r.Hashes[App]))return Upgrade(input,r,receiptHash,progress);
                    if(Verified(Child(Home,App),Recipe.Output))
                        return "已安裝 1.6，主要元件驗證通過。未重複建立副本。";
                }
                throw new IOException("既有副本或捷徑有變動，為避免覆寫，請先還原。");
            }
            if(Present(Link))throw new IOException("桌面已有同名捷徑，請保留或改名後再試。");
            string source=SourceFolder(input);
            var local=Prepare(source);
            long total=0;
            foreach(var f in catalog)
            {
                var p=Child(source,f.Key);
                if(!File.Exists(p)) throw new FileNotFoundException("原版缺少 " + f.Key);
                total+=new FileInfo(p).Length;
            }
            if(new DriveInfo(Path.GetPathRoot(Home)).AvailableFreeSpace<total+32000000L)
                throw new IOException("本機空間不足，請先保留約 500 MB。");
            var id=Guid.NewGuid().ToString("N");
            string tempLink=Path.Combine(Path.GetDirectoryName(Link),"CW500-"+id+".lnk");
            var rcp=new Ownership{Id=id};
            rcp.Hashes.Add(App,Recipe.Output);
            foreach(var pair in local.Where(v=>v.Key!=App))
                rcp.Hashes.Add(pair.Key,Digest.Of(pair.Value));
            bool moved=false, haveTemp=false;
            if(Present(stage) || Present(tempLink))throw new IOException("已有同名暫存檔。");
            Directory.CreateDirectory(stage);
            try {
                // Write the ownership record first so restoration can resume after an interruption.
                NewFile(Path.Combine(stage,Receipt),Manifest(rcp));
                int count=0;
                foreach(var pair in catalog)
                {
                    string p=Child(source,pair.Key);
                    string dest=Child(stage,pair.Key);
                    Directory.CreateDirectory(Path.GetDirectoryName(dest));
                    File.Copy(p,dest,false);
                    if(!Verified(dest,pair.Value))
                        throw new InvalidDataException("原版元件版本或內容不同，已中止。" + Environment.NewLine + pair.Key);
                    if(++count%8==0)progress(count*95/catalog.Count);
                }
                foreach(var pair in local)
                {
                    string dest=Child(stage,pair.Key);
                    NewFile(dest,pair.Value);
                    if(!Verified(dest,rcp.Hashes[pair.Key]))throw new IOException("副本寫入後驗證失敗 " + pair.Key);
                }
                File.SetAttributes(Child(stage,ProfileName),FileAttributes.ReadOnly);
                progress(97);
                Directory.Move(stage,Home);
                moved=true;
                NewLink(tempLink,Home,Format+id);
                haveTemp=true;
                if(!Ours(tempLink,Home,id))throw new IOException("無法核對桌面捷徑。");
                File.Move(tempLink,Link);
                haveTemp=false;
            } catch {
                if(haveTemp && Ours(tempLink,Home,id)) File.Delete(tempLink);
                string dir=moved?Home:stage;
                if(Present(dir))Cleanup(dir,rcp,false);
                throw;
            }
            return "已安裝並驗證雙攝副本。請從桌面「CW500 雙攝監看（補丁版）」開啟。";
        }

        private sealed class Ownership {
            internal string Id;
            internal Dictionary<string,string> Hashes=new Dictionary<string,string>(StringComparer.OrdinalIgnoreCase);
        }
        private static Ownership ReadReceipt(string folder)
        {
            var path=Child(folder,Receipt);
            if(!File.Exists(path) || new FileInfo(path).Length>4096)
                throw new IOException("同名目錄缺少有效安裝紀錄，已保留原有檔案。");
            var lines=File.ReadAllLines(path);
            var r=new Ownership();
            if(lines.Length<3 || !lines[0].StartsWith(Format) || !Regex.IsMatch(lines[0].Substring(Format.Length),@"\A[a-f0-9]{32}\z"))
                throw new IOException("無效的安裝紀錄。");
            r.Id=lines[0].Substring(Format.Length);
            foreach(string s in lines.Skip(1)) {
                if(!Regex.IsMatch(s,@"\A[0-9a-f]{64}  [a-zA-Z0-9_. ]+\z"))throw new IOException("安裝紀錄格式不符。");
                string relative=s.Substring(66);
                if(relative!=App && !Settings.Contains(relative))throw new IOException("安裝紀錄有未知項目。");
                r.Hashes.Add(relative,s.Substring(0,64));
            }
            if(!r.Hashes.ContainsKey(App) || (r.Hashes[App]!=Recipe.Output && !Previous(r.Hashes[App])) || !r.Hashes.ContainsKey(ProfileName))
                throw new IOException("安裝紀錄版本不同。");
            return r;
        }
        private static bool Verified(string path,string hash)
        {
            return File.Exists(path) && Digest.FileAt(path)==hash;
        }
        private static void RemoveFile(string path)
        {
            if(!Present(path))return;
            var a=File.GetAttributes(path);
            if((a & FileAttributes.ReadOnly)!=0) File.SetAttributes(path,a & ~FileAttributes.ReadOnly);
            File.Delete(path);
        }

        // Only paths fixed by the compiled catalog may be removed. Do not recurse
        // into unknown directories, links, recordings, logs or profiles created later.
        private void Cleanup(string root,Ownership r,bool verify)
        {
            if(root!=stage && root!=pending && root!=Home)throw new InvalidOperationException();
            Present(root);
            var dirs=new HashSet<string>();
            foreach(var pair in catalog.Concat(r.Hashes))
            {
                string file=Child(root,pair.Key);
                if(File.Exists(file) && (!verify || Verified(file,pair.Value)))RemoveFile(file);
                for(string d=Path.GetDirectoryName(file); d!=root;d=Path.GetDirectoryName(d))
                    dirs.Add(d);
            }
            foreach(string d in dirs.OrderByDescending(d=>d.Length))
                if(Present(d) && Directory.Exists(d) && !Directory.EnumerateFileSystemEntries(d).Any())Directory.Delete(d,false);
            string marker=Child(root,Receipt);
            // Keep the receipt if we still have to move user-created files.
            // A failed rename can then be retried with the same tool.
            if(verify && Directory.EnumerateFileSystemEntries(root).Any(p=>
                !String.Equals(p,marker,StringComparison.OrdinalIgnoreCase)))return;
            if(File.Exists(marker))RemoveFile(marker);
            if(!Directory.EnumerateFileSystemEntries(root).Any()) Directory.Delete(root,false);
        }

        internal string Restore(Action<int> progress)
        {
            string root=Present(pending)?pending:(Present(stage)?stage:(Present(Home)?Home:null));
            if(root==null)return "此補丁未安裝，沒有變更任何檔案。";
            Ownership r=ReadReceipt(root);
            Closed(root);
            // Also handle interruption between the two atomic upgrade writes.
            r.Hashes[App]=CommittedImage(Child(root,App),r.Hashes[App]);
            // Check each ancestor and refuse a junction before moving anything.
            foreach(var name in catalog.Keys.Concat(r.Hashes.Keys)) Child(root,name);
            string temp=Path.Combine(Path.GetDirectoryName(Link),"CW500-"+r.Id+".lnk");
            bool live=root!=stage;
            bool own=live && Ours(Link,Home,r.Id);
            bool foreign=live && Present(Link) && !own;
            if(root==Home)
            {
                Directory.Move(root,pending);
                root=pending;
            }
            if(own)File.Delete(Link);
            if(Ours(temp,Home,r.Id))File.Delete(temp);
            progress(15);
            Cleanup(root,r,true);
            string report="已還原。原版及系統 hosts 均未變更。";
            if(foreign)report+="\n桌面捷徑已有變動，已保留。";
            if(Directory.Exists(root))
            {
                string keep=Home+"-kept-"+r.Id;
                if(Present(keep))throw new IOException("保留資料夾已存在。請先核對並移開同名資料夾，再用同一版工具還原。");
                Directory.Move(root,keep);
                string marker=Child(keep,Receipt);
                if(File.Exists(marker) && ReadReceipt(keep).Id==r.Id)RemoveFile(marker);
                report+="\n修改過的檔案或新增的資料保留在\n"+keep;
            }
            return report;
        }
    }
}
