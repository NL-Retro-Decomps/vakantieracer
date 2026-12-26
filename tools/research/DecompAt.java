// Decompile functions by address, creating any Ghidra did not define (e.g.
// 0x41ba00, reached only through a function pointer).  Headless:
//   analyzeHeadless <proj_dir> vr -import .work/cd/data/spel.dat \
//       -scriptPath tools/research -postScript DecompAt.java out.c 41ba00 ...
// and later runs with -process spel.dat -noanalysis instead of -import.
import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.*;
import ghidra.program.model.address.*;
import ghidra.program.model.listing.*;
import ghidra.app.cmd.function.CreateFunctionCmd;
import java.io.*;
public class DecompAt extends GhidraScript {
  public void run() throws Exception {
    String[] a = getScriptArgs();
    PrintWriter out = new PrintWriter(new FileWriter(a[0]));
    DecompInterface d = new DecompInterface(); d.openProgram(currentProgram);
    for (int i = 1; i < a.length; i++) {
      Address ad = toAddr(Long.parseLong(a[i], 16));
      Function f = getFunctionAt(ad);
      if (f == null) { new CreateFunctionCmd(ad).applyTo(currentProgram); f = getFunctionAt(ad); }
      out.println("// ==== 0x" + a[i]);
      if (f == null) { out.println("null"); continue; }
      DecompileResults r = d.decompileFunction(f, 120, monitor);
      out.println(r.getDecompiledFunction() == null ? "fail: " + r.getErrorMessage() : r.getDecompiledFunction().getC());
    }
    out.close();
  }
}
