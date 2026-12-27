import { describe, expect, it } from "vitest";
import procmetrix from "@/index";
import si from "systeminformation";
import { realpathSync } from "node:fs";
import path from "node:path";
import { approx, isWindows } from "./helpers";

function normalizePath(value: string) {
  const normalized = path.normalize(realpathSync.native(path.resolve(value)));

  if (isWindows) return normalized.toLowerCase();
  return normalized;
}

describe("Process Information", () => {
  it("returns the current process ID", () => {
    const pid = procmetrix.get_pid();
    expect(pid).toBe(process.pid);
  });

  it("returns true for the current process ID", () => {
    const exists = procmetrix.pid_exists(process.pid);
    expect(exists).toBe(true);
  });

  it("lists the current process ID", () => {
    const pids = procmetrix.list_pids();
    expect(pids).toContain(process.pid);
  });

  it("returns the parent process ID", () => {
    const ppid = procmetrix.get_proc_parent_pid(process.pid);
    expect(ppid).toBe(process.ppid);
  });

  it("returns a non-empty process name", () => {
    const procName = procmetrix.get_proc_name(process.pid);
    expect(procName).not.toBe("");
  });

  it("returns the current executable path", () => {
    const exe = procmetrix.get_proc_exe(process.pid);
    const actual = normalizePath(exe);
    const expected = normalizePath(process.execPath);
    expect(actual).toBe(expected);
  });

  it("returns the current working directory", () => {
    const cwd = procmetrix.get_proc_cwd(process.pid);
    const actual = normalizePath(cwd);
    const expected = normalizePath(process.cwd());
    expect(actual).toBe(expected);
  });

  it("returns the current process command line", () => {
    const args = procmetrix.get_proc_cmdline(process.pid);
    // Combine Node options and script arguments, excluding platform-dependent argv[0].
    const expectedArgs = [...process.execArgv, ...process.argv.slice(1)];

    for (const expectedArg of expectedArgs) {
      expect(args).toContain(expectedArg);
    }
  });

  it("returns the current process environment", () => {
    // Compare only OS environment entries; Vitest may add Node-only variables.
    let expectedEnviron = process.env;
    let environ = procmetrix.get_proc_environ(process.pid);

    // Environment variables in Windows need to be case normalized
    if (isWindows) {
      expectedEnviron = Object.fromEntries(
        Object.entries(expectedEnviron).map(
          ([key, value]) => [key.toLowerCase(), value] as const,
        ),
      );
      environ = Object.fromEntries(
        Object.entries(environ).map(
          ([key, value]) => [key.toLowerCase(), value] as const,
        ),
      );
    }

    // Check each value returned by procmetrix against Node's environment
    for (const [key, actualValue] of Object.entries(environ)) {
      const expectedValue = expectedEnviron[key];
      if (!expectedValue) continue;
      expect(actualValue, `environment variable ${key}`).toBe(expectedValue);
    }
  });

  it("matches process RSS from systeminformation", async () => {
    // Get expected process memory using SI
    const systemProcesses = await si.processes();
    const systemProcess = systemProcesses.list.find(
      (entry) => entry.pid === process.pid,
    );

    if (systemProcess === undefined) {
      throw new Error("systeminformation did not return the current process");
    }
    const expectedRssKiB = Math.floor(systemProcess.memRss);

    // Get tested process memory from procmetrix
    const memoryInfo = procmetrix.get_proc_memory_info(process.pid);
    const actualRssKiB = Math.floor(memoryInfo.rss / 1024);

    approx("process RSS [KiB]", expectedRssKiB, actualRssKiB, 0.05, 1);
  });

  it("matches current process CPU times", () => {
    // Bracket measurements from node and procmetrix to reduce effect of different instants
    const before = process.cpuUsage();
    const cpuTimes = procmetrix.get_proc_cpu_times(process.pid);
    const after = process.cpuUsage();

    // One 10 ms native accounting tick.
    const cpuTimeTolerance = 0.01;

    // Compare user time
    const expectedUserBefore = before.user / 1_000_000;
    const expectedUserAfter = after.user / 1_000_000;
    const actualUser = cpuTimes.user;

    expect(actualUser).toBeGreaterThanOrEqual(
      expectedUserBefore - cpuTimeTolerance,
    );
    expect(actualUser).toBeLessThanOrEqual(
      expectedUserAfter + cpuTimeTolerance,
    );

    // Compare system time
    const expectedSystemBefore = before.system / 1_000_000;
    const expectedSystemAfter = after.system / 1_000_000;
    const actualSystem = cpuTimes.system;

    expect(actualSystem).toBeGreaterThanOrEqual(
      expectedSystemBefore - cpuTimeTolerance,
    );
    expect(actualSystem).toBeLessThanOrEqual(
      expectedSystemAfter + cpuTimeTolerance,
    );

    // Node doesnt offer these, so only check sanity
    expect(cpuTimes.children_user).toBeGreaterThanOrEqual(0);
    expect(cpuTimes.children_system).toBeGreaterThanOrEqual(0);
  });

  it("calculates process CPU time deltas and sums", () => {
    // Use synthetic snapshots to enforce deterministic calculation
    const before = {
      user: 1,
      system: 2,
      children_user: 3,
      children_system: 4,
    };
    const after = {
      user: 1.75,
      system: 1.5,
      children_user: 4,
      children_system: 2,
    };

    // Check time difference
    const delta = procmetrix.get_proc_cpu_times_delta(before, after);
    expect(delta).toEqual({
      user: 0.75,
      system: 0,
      children_user: 1,
      children_system: 0,
    });

    // Check time summation
    const sum = procmetrix.get_proc_cpu_times_sum(delta);
    expect(sum).toBe(0.75);
  });
});
