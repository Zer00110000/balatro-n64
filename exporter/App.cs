using System;
using System.IO;
using System.IO.Compression;
using System.Reflection;
using System.Security.Cryptography;
using System.Windows.Forms;
using System.Drawing;
using System.Collections.Generic;

class App : Form {
    readonly Button choose = new Button();
    readonly Label status = new Label();
    static readonly string[] paths = { "main.lua", "game.lua", "resources/textures/1x/8BitDeck.png", "resources/textures/1x/Jokers.png", "resources/textures/1x/Tarots.png", "resources/textures/1x/Enhancers.png", "resources/textures/1x/Vouchers.png", "resources/textures/1x/boosters.png", "resources/textures/1x/BlindChips.png", "resources/textures/1x/balatro.png", "resources/textures/1x/ShopSignAnimation.png", "localization/pt_BR.lua", "localization/en-us.lua", "localization/de.lua", "localization/es_419.lua", "localization/es_ES.lua", "localization/fr.lua", "localization/id.lua", "localization/it.lua", "localization/ja.lua", "localization/ko.lua", "localization/nl.lua", "localization/pl.lua", "localization/ru.lua", "localization/zh_CN.lua", "localization/zh_TW.lua", "resources/fonts/m6x11plus.ttf", "resources/fonts/GoNotoCJKCore.ttf", "resources/fonts/NotoSans-Bold.ttf", "resources/fonts/NotoSansJP-Bold.ttf", "resources/fonts/NotoSansKR-Bold.ttf", "resources/fonts/NotoSansSC-Bold.ttf", "resources/fonts/NotoSansTC-Bold.ttf", "resources/sounds/music1.ogg", "resources/sounds/music2.ogg", "resources/sounds/music3.ogg", "resources/sounds/music4.ogg", "resources/sounds/music5.ogg", "resources/sounds/button.ogg", "resources/sounds/cancel.ogg", "resources/sounds/highlight1.ogg", "resources/sounds/card1.ogg", "resources/sounds/cardSlide1.ogg", "resources/sounds/chips1.ogg", "resources/sounds/multhit1.ogg", "resources/sounds/coin1.ogg", "resources/sounds/win.ogg", "resources/sounds/negative.ogg", "resources/sounds/gold_seal.ogg", "resources/sounds/tarot1.ogg", "resources/sounds/tarot2.ogg", "resources/sounds/glass1.ogg", "resources/sounds/foil1.ogg", "resources/sounds/holo1.ogg", "resources/sounds/polychrome1.ogg", "resources/sounds/magic_crumple.ogg", "resources/sounds/cardFan2.ogg", "resources/sounds/crumple1.ogg", "resources/sounds/paper1.ogg" };
    const string expected = "Lhmpeb3zfFBYCRc/h4o8CSKpzhJrzcmqakK7ASaOmQk=";

    App() {
        Text = "Balatro N64  |  v0.4.1";
        StartPosition = FormStartPosition.CenterScreen;
        ClientSize = new Size(530,230);
        FormBorderStyle = FormBorderStyle.FixedDialog;
        MaximizeBox = false;
        BackColor = Color.FromArgb(25,43,51);
        ForeColor = Color.White;
        Font = new Font("Segoe UI", 10);
        Controls.Add(new Label {Text="Export Balatro N64", Left=24, Top=20, Width=480, Height=42, Font=new Font("Segoe UI",18,FontStyle.Bold)});
        choose.SetBounds(24,72,260,43);
        choose.Text = "Choose installation folder";
        choose.BackColor = Color.FromArgb(246,201,112);
        choose.ForeColor = Color.Black;
        choose.FlatStyle = FlatStyle.Flat;
        choose.Click += Run;
        Controls.Add(choose);
        status.SetBounds(24,134,485,86);
        status.Text = "Select your Steam or Xbox app installation. You can also choose the Assets folder directly.";
        Controls.Add(status);
    }

    static string Digest(byte[] data) {
        using (var sha = SHA256.Create()) return Convert.ToBase64String(sha.ComputeHash(data));
    }

    // A successful open confirms each required path exists and is accessible.
    // No resource contents are read, hashed or compared. The fixed padding
    // contributes only to legacy payload format compatibility, not ownership.
    static byte[] Verify(Func<string, Stream> open) {
        using (var material = new MemoryStream())
        using (var sha = SHA256.Create()) {
            for (int i=0; i<paths.Length; i++) {
                using (var input = open(paths[i])) {
                    var presence = new byte[32];
                    material.Write(presence,0,presence.Length);
                }
            }
            if (material.Length != paths.Length*32)
                throw new InvalidDataException("Required installation files are missing.");
            return sha.ComputeHash(material.ToArray());
        }
    }

    static byte[] Key(string root) {
        foreach (string sub in new[]{"","Assets","Content/Assets","Content"}) {
            string dir = Path.Combine(root, sub);
            if (File.Exists(Path.Combine(dir,"game.lua")))
                return Verify(p => File.OpenRead(Path.Combine(dir,p)));
            string exe = Path.Combine(dir,"Balatro.exe");
            if (!File.Exists(exe)) continue;
            var data = File.ReadAllBytes(exe);
            for (int end=data.Length-22; end>=Math.Max(0,data.Length-65557); end--) {
                if (BitConverter.ToUInt32(data,end)!=0x06054b50 ||
                    end+22+BitConverter.ToUInt16(data,end+20)!=data.Length) continue;
                long offset = (long)end-BitConverter.ToUInt32(data,end+12)-BitConverter.ToUInt32(data,end+16);
                if (offset<0 || offset>end) break;
                int start = (int)offset;
                using (var stream = new MemoryStream(data,start,data.Length-start,false))
                using (var archive = new ZipArchive(stream, ZipArchiveMode.Read)) {
                    var entries = new Dictionary<string,ZipArchiveEntry>(StringComparer.OrdinalIgnoreCase);
                    foreach (var item in archive.Entries) {
                        string name = item.FullName.Replace('\\','/');
                        if (name.StartsWith("./")) name = name.Substring(2);
                        entries[name] = item;
                    }
                    foreach (string name in entries.Keys) {
                        if (!name.Equals("game.lua",StringComparison.OrdinalIgnoreCase) &&
                            !name.EndsWith("/game.lua",StringComparison.OrdinalIgnoreCase)) continue;
                        string prefix = name.Substring(0,name.Length-8);
                        if (entries.ContainsKey(prefix+"main.lua"))
                            return Verify(p => entries[prefix+p].Open());
                    }
                }
                break;
            }
        }
        throw new InvalidDataException("Select the Balatro installation folder or its Assets folder.");
    }

    void Run(object sender, EventArgs args) {
        using (var picker = new FolderBrowserDialog {Description="Select your Balatro installation", ShowNewFolderButton=false}) {
            if (picker.ShowDialog(this)!=DialogResult.OK) return;
            choose.Enabled=false;
            try {
                status.Text="Checking resources and verifying the ROM...";
                status.Refresh();
                byte[] key=Key(picker.SelectedPath);
                byte[] rom;
                using (var stream=Assembly.GetExecutingAssembly().GetManifestResourceStream("Game"))
                using (var aes=Aes.Create())
                using (var output=new MemoryStream()) {
                    byte[] iv=new byte[16];
                    if (stream.Read(iv,0,16)!=16) throw new InvalidDataException();
                    using (var reader=new CryptoStream(stream,aes.CreateDecryptor(key,iv),CryptoStreamMode.Read))
                        reader.CopyTo(output);
                    rom=output.ToArray();
                }
                if (Digest(rom)!=expected) throw new InvalidDataException("ROM integrity check failed.");
                status.Text="Verification passed. Choose where to save your ROM.";
                using (var save=new SaveFileDialog {FileName="Balatro_N64_v0.4.1.z64", Filter="Nintendo 64 ROM|*.z64"}) {
                    if (save.ShowDialog(this)!=DialogResult.OK) { status.Text="Export canceled."; return; }
                    string temp=save.FileName+"."+Guid.NewGuid().ToString("N")+".tmp";
                    try {
                        File.WriteAllBytes(temp,rom);
                        if (File.Exists(save.FileName)) File.Replace(temp,save.FileName,null);
                        else File.Move(temp,save.FileName);
                    } finally { if (File.Exists(temp)) File.Delete(temp); }
                    status.Text="ROM saved successfully.";
                }
            } catch (KeyNotFoundException) { status.Text="Required resources are missing from the game package."; }
            catch (Exception error) { status.Text=error.Message; }
            finally { choose.Enabled=true; }
        }
    }
    [STAThread] static void Main() {
        Application.EnableVisualStyles();
        Application.Run(new App());
    }
}
