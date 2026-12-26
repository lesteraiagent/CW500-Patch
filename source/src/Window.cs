using System;
using System.Diagnostics;
using System.Drawing;
using System.IO;
using System.Threading;
using System.Windows.Forms;

[assembly:System.Reflection.AssemblyTitle("CW500 雙攝補丁工具")]
[assembly:System.Reflection.AssemblyDescription("非官方個人相容性研究工具")]
[assembly:System.Reflection.AssemblyVersion("1.6.0.0")]
namespace LensPair
{
    internal sealed class Window : Form
    {
        readonly Installer manager;
        readonly TextBox path = new TextBox();
        readonly Label message = new Label();
        readonly ProgressBar bar = new ProgressBar();
        readonly Button apply=new Button(), undo=new Button(), browse=new Button();
        bool busy;
        static readonly Color Ink=Color.FromArgb(27,46,65);
        static readonly Color Ocean=Color.FromArgb(0,93,112);
        Label TextAt(string text,int y,int h,float pt,Color c,bool bold)
        {
            var a=new Label {Text=text,Location=new Point(30,y), Size=new Size(586,h),
                Font=new Font(Font.FontFamily,pt,bold?FontStyle.Bold:FontStyle.Regular),
                ForeColor=c,UseMnemonic=false };
            Controls.Add(a); return a;
        }
        void ButtonAt(Button b,string text,int x,int y,int w,int h,bool hot)
        {
            b.Text=text; b.SetBounds(x,y,w,h);
            b.FlatStyle=FlatStyle.Flat; b.FlatAppearance.BorderColor=hot?Ocean:Color.FromArgb(157,177,186);
            b.BackColor=hot?Ocean:Color.White; b.ForeColor=hot?Color.White:Ink;
            b.Cursor=Cursors.Hand;
            Controls.Add(b);
        }
        internal Window()
        {
            Text="CW500 雙攝補丁工具   1.6";
            Font=new Font("Microsoft JhengHei UI",10F);
            AutoScaleDimensions=new SizeF(96,96);
            AutoScaleMode=AutoScaleMode.Dpi;
            ClientSize=new Size(644,484); BackColor=Color.FromArgb(246,249,250);
            FormBorderStyle=FormBorderStyle.FixedDialog; StartPosition=FormStartPosition.CenterScreen;
            MaximizeBox=false;
            manager=new Installer(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),
                                  Environment.GetFolderPath(Environment.SpecialFolder.DesktopDirectory));
            TextAt("CW500  雙攝補丁",24,42,20,Ink,true);
            TextAt("非官方個人研究工具     /     IMI Camera 1.7.9.2   ·   Windows x86",72,27,10,Ocean,true);
            TextAt("原廠安裝資料夾",118,25,10,Ink,true);
            path.SetBounds(30,150,475,30); path.AccessibleName="原廠安裝資料夾";
            path.Text=Installer.Detect(); Controls.Add(path);
            ButtonAt(browse,"選擇…",515,146,98,33,false);
            browse.Click+=delegate {
                using(var ofd=new OpenFileDialog{Title="選擇已安裝的原廠 IMI Camera.exe",Filter="IMI Camera|IMI Camera.exe"}) {
                    if(ofd.ShowDialog(this)==DialogResult.OK)path.Text=Path.GetDirectoryName(ofd.FileName);
                }
            };
            TextAt("建立或升級未簽章的本機副本。原版與系統 hosts 維持原狀。\n套用前請確認有權修改，並關閉 IMI 及登入視窗。",191,55,10,Ink,false);
            ButtonAt(apply,"一鍵套用",30,255,282,47,true);
            ButtonAt(undo,"一鍵還原",328,255,285,47,false);
            apply.Click+=delegate { Run(true); };
            undo.Click+=delegate { Run(false); };
            bar.SetBounds(30,320,583,7); Controls.Add(bar);
            message.SetBounds(30,340,583,100); message.ForeColor=Ink; message.UseMnemonic=false;
            message.Text=Directory.Exists(manager.Home)?"「一鍵套用」可將驗證通過的 1.3、1.4 或 1.5 升級為 1.6。\n「一鍵還原」移除補丁副本，保留原版及使用者新增的檔案。":
                (path.Text.Length==0?"請選擇原版主程式。還原時不需要原版安裝資料夾。":"準備就緒。副本約需 400 MB，請保留至少 500 MB 空間。");
            message.AutoEllipsis=true; Controls.Add(message);
            foreach(var item in new[]{"README.md","LICENSE.md"})
            {
                string file=Path.Combine(AppDomain.CurrentDomain.BaseDirectory,item);
                var a=new LinkLabel{Text=item.StartsWith("L")?"個人非商業授權":"查看使用說明",
                    Location=new Point(item.StartsWith("L")?158:30,442),Size=new Size(125,31),
                    LinkColor=Ocean,VisitedLinkColor=Ocean};
                a.LinkClicked+=delegate {
                    if(!File.Exists(file)) {MessageBox.Show(this,"請從原始碼重新建置，並保留 out 資料夾內的說明和授權文件。");return;}
                    Process.Start(new ProcessStartInfo(Path.Combine(Environment.SystemDirectory,"notepad.exe"),"\""+file+"\""){UseShellExecute=false});
                };
                Controls.Add(a);
            }
            FormClosing+=delegate(object sender, FormClosingEventArgs e){ if(busy)e.Cancel=true; };
        }
        void Run(bool install)
        {
            if(busy)return;
            busy=true;
            string folder=path.Text.Trim().Trim('"');
            apply.Enabled=undo.Enabled=browse.Enabled=path.Enabled=false;
            bar.Value=0;message.ForeColor=Ocean;
            message.Text=install?"正在核對檔案並建立或升級副本…":"正在核對安裝紀錄並還原…";
            Thread worker=new Thread(delegate() {
                bool success=false;
                string result;
                try {
                    using(var mutex=new Mutex(false,@"Local\CW500-LensPair-1792-v1"))
                    {
                        bool locked;
                        try{locked=mutex.WaitOne(0);}catch(AbandonedMutexException){locked=true;}
                        if(!locked)throw new IOException("已有另一個補丁作業進行中。");
                        try {
                            Action<int> step=delegate(int v) { BeginInvoke((Action)delegate {bar.Value=v;}); };
                            result=install?manager.Install(folder,step):manager.Restore(step);
                            success=true;
                        } finally {mutex.ReleaseMutex();}
                    }
                } catch(Exception ex){ result="作業未完成。"+ex.Message; }
                BeginInvoke((Action)delegate {
                    bar.Value=success?100:0;
                    message.Text=result; message.ForeColor=success?Ocean:Color.FromArgb(154,46,24);
                    busy=false; apply.Enabled=undo.Enabled=browse.Enabled=path.Enabled=true;
                    if(!success || result.Length>83) MessageBox.Show(this,result,Text,MessageBoxButtons.OK,
                        success?MessageBoxIcon.Information:MessageBoxIcon.Warning);
                });
            });
            worker.SetApartmentState(ApartmentState.STA);worker.Start();
        }
        [STAThread]
        static void Main()
        {
            Application.EnableVisualStyles();
            Application.SetCompatibleTextRenderingDefault(false);
            try{Application.Run(new Window());}
            catch(Exception e){MessageBox.Show(e.Message,"CW500",MessageBoxButtons.OK,MessageBoxIcon.Error);}
        }
    }
}
