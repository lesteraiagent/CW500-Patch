// CW500 1.6. Only the pinned x86 application and locally built adapter are supported.
// This source contains no prebuilt adapter, original sections or device settings.
using System;
using System.Collections.Generic;
using System.IO;
using System.Reflection;
using System.Text;

namespace LensPair
{
    internal static class Recipe
    {
        internal const string Input = "3bfa177157e3e9d1493a903cc20a6f354b32f6ea27f1761bd280a1d660f05e9e";
        internal const string Output = "cab4b60d750ffd3520a8ecf0ca322cce55e5b3d50653022c59881fb96f1907b0";
        private const string ObjectHash = "700d64bbaf26b7ee7def73a818b621946b7f32cd998b566040729fb8232b0679";
        private const int Base = 0x400000, CodeRva = 0x8d3000, DataRva = 0x8d9000;
        private const int CodeFile = 9233408, DataFile = 9255424, FixupFile = DataFile + 23280;
        private const int OriginalFixups = 123192, NewFixups = 744;
        private const int AppDelta = 0xc00;
        private const int TextLength = 21408, ConstLength = 568, CodeLength = 21994;

        private static void Require(bool ok, string message)
        {
            if (!ok) throw new InvalidDataException(message);
        }

        private static byte[] ReadAdapter()
        {
            using (var file = typeof(Recipe).Assembly.GetManifestResourceStream("cw500.obj"))
            {
                Require(file != null && file.Length == 28770, "雙攝模組長度不符，請核對編譯環境。");
                var obj = new BinaryReader(file).ReadBytes(28770);
                Require(Digest.Of(obj) == ObjectHash, "雙攝模組驗證失敗，請核對 Zig 版本、原始碼和編譯參數。");
                return obj;
            }
        }

        private static void Put(byte[] data, int at, byte[] part)
        {
            Buffer.BlockCopy(part, 0, data, at, part.Length);
        }

        private static void Write(byte[] data, int at, int value)
        {
            Put(data, at, BitConverter.GetBytes(value));
        }

        private sealed class Adapter
        {
            internal readonly byte[] Code = new byte[CodeLength];
            internal readonly Dictionary<string, int> Entry = new Dictionary<string, int>();
            private readonly SortedDictionary<int, SortedSet<ushort>> pages =
                new SortedDictionary<int, SortedSet<ushort>>();

            private void Fixup(int codeOffset)
            {
                int rva = CodeRva + codeOffset;
                int page = rva & ~4095;
                SortedSet<ushort> items;
                if (!pages.TryGetValue(page, out items)) pages[page] = items = new SortedSet<ushort>();
                items.Add((ushort)(0x3000 | (rva & 4095)));
            }

            private static string Symbol(byte[] obj, int pos, int strings)
            {
                if (BitConverter.ToInt32(obj, pos) == 0)
                {
                    int at = strings + BitConverter.ToInt32(obj, pos + 4);
                    int end = Array.IndexOf(obj, (byte)0, at);
                    return Encoding.ASCII.GetString(obj, at, end - at);
                }
                return Encoding.ASCII.GetString(obj, pos, 8).TrimEnd('\0');
            }

            // Resolve only the sections and five library references of our verified
            // cw500.c build. There is no facility to load arbitrary object files.
            internal Adapter()
            {
                byte[] obj = ReadAdapter();
                Require(BitConverter.IsLittleEndian && BitConverter.ToUInt16(obj, 0) == 0x14c,
                        "需要 x86 目標的雙攝模組。");
                int text = 20, constants = 20 + 40 * 3;
                Buffer.BlockCopy(obj, BitConverter.ToInt32(obj, text + 20), Code, 0, 21394); // zero padding to the aligned constant pool
                Buffer.BlockCopy(obj, BitConverter.ToInt32(obj, constants + 20), Code, TextLength, ConstLength);
                int ptr = BitConverter.ToInt32(obj, 8);
                int count = BitConverter.ToInt32(obj, 12);
                int[] addresses = new int[count];
                int end = TextLength + ConstLength;
                for (int i = 0; i < count; )
                {
                    int at = ptr + i * 18;
                    string name = Symbol(obj, at, ptr + count * 18);
                    int section = BitConverter.ToInt16(obj, at + 12);
                    int offset = BitConverter.ToInt32(obj, at + 8);
                    if (section == 1 || section == 4)
                    {
                        addresses[i] = Base + CodeRva + offset + (section == 4 ? TextLength : 0);
                        if (obj[at + 16] == 2) Entry.Add(name.Substring(1), addresses[i]);
                    }
                    else if (section == 2 || section == 3) addresses[i] = Base + DataRva + offset;
                    else if (section == 0)
                    {
                        switch (name)
                        {
                            case "__imp__GetModuleHandleW@4": addresses[i] = 0x52b218; break;
                            case "__imp__GetSystemTimeAsFileTime@4": addresses[i] = 0x52b234; break;
                            default:
                                int address;
                                switch (name)
                                {
                                    case "_memcpy": address = 0x52ce48; break;
                                    case "_strstr": address = 0x52ce68; break;
                                    case "_strtol": address = 0x52ceb4; break;
                                    default: throw new InvalidDataException("未知的模組相依項目。");
                                }
                                addresses[i] = Base + CodeRva + end;
                                Code[end++] = 0xff;
                                Code[end++] = 0x25;
                                Fixup(end);
                                Write(Code, end, address);
                                end += 4;
                                break;
                        }
                    }
                    i += 1 + obj[at + 17];
                }
                Require(end == CodeLength, "雙攝模組大小不符。");
                int rel = BitConverter.ToInt32(obj, text + 24);
                int total = BitConverter.ToUInt16(obj, text + 32);
                for (int j = 0; j < total; j++, rel += 10)
                {
                    int at = BitConverter.ToInt32(obj, rel);
                    int link = addresses[BitConverter.ToInt32(obj, rel + 4)];
                    Require(link != 0, "未解析的雙攝模組符號。");
                    int kind = BitConverter.ToUInt16(obj, rel + 8);
                    int value = unchecked(BitConverter.ToInt32(Code, at) + link);
                    if (kind == 20) value = unchecked(value - (Base + CodeRva + at + 4));
                    else if (kind == 6) Fixup(at);
                    else throw new InvalidDataException("未知的雙攝模組重定位。");
                    Write(Code, at, value);
                }
            }

            internal byte[] Relocations()
            {
                using (var stream = new MemoryStream())
                using (var writer = new BinaryWriter(stream))
                {
                    foreach (var pair in pages)
                    {
                        int n = pair.Value.Count;
                        writer.Write(pair.Key);
                        writer.Write(8 + 2 * (n + n % 2));
                        foreach (ushort v in pair.Value) writer.Write(v);
                        if (n % 2 != 0) writer.Write((ushort)0);
                    }
                    Require(stream.Length == NewFixups, "雙攝模組重定位長度不符。");
                    return stream.ToArray();
                }
            }
        }

        // Also called by the offline build check before the user has installed IMI.
        internal static void CheckBuild()
        {
            var adapter = new Adapter();
            adapter.Relocations();
            Require(adapter.Entry.Count == 26, "雙攝模組介面不完整。");
        }

        private static void Section(byte[] image, int at, string name, int size,
                                    int rva, int rawSize, int file, int flags)
        {
            Put(image, at, Encoding.ASCII.GetBytes(name));
            Write(image, at + 8, size);
            Write(image, at + 12, rva);
            Write(image, at + 16, rawSize);
            Write(image, at + 20, file);
            Write(image, at + 36, flags);
        }

        internal static byte[] Apply(byte[] source)
        {
            Require(source != null && source.Length == 9245512 && Digest.Of(source) == Input,
                    "原廠主程式不符。只支援指定的 IMI Camera 1.7.9.2 x86，請使用未修改的原版。");
            var adapter = new Adapter();
            var image = new byte[9402880];
            // Start with the user's local copy. The original signature cannot apply
            // to the new file, so the signature directory is empty in the copy.
            Buffer.BlockCopy(source, 0, image, 0, CodeFile);
            Array.Clear(image, 504, 8);
            Put(image, 0x8aff92, Encoding.ASCII.GetBytes("level='asInvoker'".PadRight(28)));
            Put(image, 8515944, Encoding.ASCII.GetBytes("profile-disabled.invalid"));
            foreach (int at in new[] { 0x133b94, 0x133bb8 })
                Put(image, at, Encoding.Unicode.GetBytes("cw500dual"));
            // Both lenses share a camera identity, so do not use legacy per-device ordering.
            Put(image, 0x59dd6, new byte[] { 0x31, 0xd2, 0x90, 0x90 });

            Action<int, string> call = delegate(int site, string function)
            {
                image[site] = 0xe8;
                Write(image, site + 1, adapter.Entry[function] - (Base + AppDelta + site + 5));
            };
            call(0xb3d1c, "nextLens");
            call(0xb3d67, "makeLens");
            call(0x59c39, "makeWidget");
            call(0x52a0, "hasMotorControl");
            call(0x5a01f, "gridReady");
            call(0x7354, "firstShow");
            Write(image, 0x1349ac, adapter.Entry["mainNative"]);
            Write(image, 0x5cd7c, adapter.Entry["titleClose"]);
            foreach (int at in new[] { 0x5b547, 0x5b6af }) call(at, "closingPage");
            call(0xc91c2, "refreshAllowed");
            call(0x823ec, "indexApplied");
            call(0x9bbb9, "seekAt");
            Write(image, 0x81ca8, adapter.Entry["seekAt"]);
            foreach (int at in new[] { 0x828c3, 0x8297c }) call(at, "selected");
            foreach (int at in new[] { 0x5355, 0x85bb, 0x55004 }) call(at, "lensTitle");
            call(0xa445d, "renamed");
            call(0xcab7a, "receiveFrame");
            call(0x84f6d, "liveDate");
            call(0xda1a7, "queueAudio");
            call(0x7e9a, "displayTick");
            call(0xb741b, "publishAudio");
            call(0xbca2f, "pictureQueued");
            call(0xbcac1, "imageEmpty");
            call(0xc8540, "pictureReady");
            call(0xc8786, "pictureReady");
            call(0x71dd6, "showPicture");
            int[] sites = { 0xc55d9, 0xc5800, 0xc5f3f, 0xc630e, 0xc5c10, 0xc6786, 0xc7661, 0xc6b66, 0xc6e5f, 0xc5905, 0xc9340 };
            byte[] registers = { 81, 82, 82, 80, 82, 82, 82, 81, 82, 81, 80 };
            for (int i = 0; i < sites.Length; ++i)
            {
                Put(image, sites[i] - 4, new byte[] { registers[i], 0x90, 0x90, 0x90 });
                call(sites[i], i < 9 ? "lensCommand" : "readIndex");
            }

            // All layout values and the PE checksum are for this exact release only.
            Put(image, 358, BitConverter.GetBytes((ushort)7));
            Write(image, 380, 1240576);
            Write(image, 384, 8166400);
            Write(image, 432, 9424896);
            Write(image, 440, 9427550);
            Write(image, 512, DataRva + 23280);
            Write(image, 516, OriginalFixups + NewFixups);
            Section(image, 800, ".lenses", CodeLength, CodeRva, 22016, CodeFile, 0x60000020);
            Section(image, 840, ".lensdat", 147216, DataRva, 147456, DataFile, unchecked((int)0xc0000040));
            Put(image, CodeFile, adapter.Code);
            Buffer.BlockCopy(source, 9110016, image, FixupFile, OriginalFixups);
            Put(image, FixupFile + OriginalFixups, adapter.Relocations());
            Require(Digest.Of(image) == Output, "生成結果不符 1.6，未安裝副本。");
            return image;
        }
    }
}
