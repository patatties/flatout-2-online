# pack.ps1: maakt de ene .exe. Uitvoer is prive: spelbestanden horen niet in de publieke repo.
# -Game: map met de spelbestanden (GOG), -Bin: uitvoer van build.cmd plus steam_api.dll en d3dx9_30.dll, -Out: de nieuwe .exe
param([Parameter(Mandatory)][string]$Game,[Parameter(Mandatory)][string]$Bin,[Parameter(Mandatory)][string]$Out)
$ErrorActionPreference='Stop'
Add-Type -TypeDefinition @'
using System; using System.IO; using System.Text;
public static class Fo2Pack {
  static ulong Fnv(byte[] b){ ulong h=14695981039346656037UL; unchecked { foreach(byte x in b) h=(h^x)*1099511628211UL; } return h; }
  public static void Make(string stub,string[] big,string[] small,string o){
    string t=o+".new"; using(var f=new FileStream(t,FileMode.Create,FileAccess.Write,FileShare.None,1<<20)){
      byte[] s=File.ReadAllBytes(stub); const int head=4<<20; if(s.Length>2<<20) throw new Exception("starter te groot"); f.Write(s,0,s.Length); f.Write(new byte[head-s.Length],0,head-s.Length);
      var tab=new MemoryStream(); var w=new BinaryWriter(tab); int n=0;
      foreach(bool ex in new[]{false,true}) foreach(string p in ex?small:big){
        byte[] nm=new byte[48]; byte[] q=Encoding.ASCII.GetBytes(Path.GetFileName(p)); if(q.Length>47) throw new Exception("naam te lang"); Array.Copy(q,nm,q.Length);
        long off=f.Position; ulong h=0; if(ex){ byte[] b=File.ReadAllBytes(p); h=Fnv(b); f.Write(b,0,b.Length);} else using(var i=File.OpenRead(p)) i.CopyTo(f,1<<20);
        w.Write(nm); w.Write((ulong)off); w.Write((ulong)(f.Position-off)); w.Write(h); w.Write(ex?1:0); n++; }
      long tp=f.Position; byte[] a=tab.ToArray(); f.Write(a,0,a.Length); var e=new BinaryWriter(f); e.Write((ulong)tp); e.Write(n); e.Write(0); e.Write(Encoding.ASCII.GetBytes("FO2PACK1")); e.Flush();
      if(f.Length>=4294967296L) throw new Exception("groter dan 4 GB: dat start Windows niet"); }
    if(File.Exists(o)) File.Delete(o); File.Move(t,o); } }
'@
$exe="$Game\FlatOut2.exe"
if((Get-FileHash $exe).Hash -ne '612C6C45D6E675B11751FEDB3A11D7674FA381CDA1921EC852073464C3D5BA20'){ throw 'Onbekende FlatOut2.exe: alleen de GOG-versie 1.2 wordt ondersteund' }
$big='fo2a.bfs','fo2b.bfs','fo2c.bfs','patch1.bfs','filesystem','patch' | % { (Resolve-Path "$Game\$_").Path }
$small=@((Resolve-Path $exe).Path)+('hook.dll','steam_api.dll','d3dx9_30.dll' | % { (Resolve-Path "$Bin\$_").Path })
[Fo2Pack]::Make((Resolve-Path "$Bin\start.exe").Path,$big,$small,$ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Out))
Get-Item $Out | Select-Object FullName,Length
