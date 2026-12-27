/**
 * Every attribute represents the time in seconds,
 * that the CPU has spent in the given mode.
 */
export interface CpuTimes {
  user: number;
  system: number;
  idle: number;
  nice: number;
  iowait: number;
  irq: number;
  softirq: number;
  steal: number;
  guest: number;
  guest_nice: number;
  interrupt: number;
  dpc: number;
}

/**
 * The current frequency and scaling range for a CPU, in Mhz
 */
export interface CpuFreq {
  cur: number;
  min: number;
  max: number;
}

/**
 * Statistics about system memory usage.
 */
export interface SystemVirtualMemory {
  total: number;
  available: number;
  used: number;
  free: number;
  active: number;
  inactive: number;
  buffers: number;
  cached: number;
  shared: number;
  slab: number;
  ratio: number;
}

/**
 * System swap memory statistics.
 */
export interface SystemSwapMemory {
  total: number;
  used: number;
  free: number;
  swap_in: number;
  swap_out: number;
  ratio: number;
}

/**
 * Memory information about a process.
 */
export interface ProcessMemoryInfo {
  rss: number;
  vms: number;
  shared: number;
  text: number;
  lib: number;
  data: number;
  dirty: number;
}

/**
 * Accumulated process times, in seconds.
 */
export interface ProcessCpuTimes {
  user: number;
  system: number;
  children_user: number;
  children_system: number;
}

/**
 * Library for retrieving system and process metrics.
 */
export interface Procmetrix {
  /**
   * Gets the number of physical CPU cores.
   */
  cpu_count_physical(): number;

  /**
   * Gets the number of logical CPUs.
   */
  cpu_count_logical(): number;

  /**
   * Return system total CPU times.
   */
  cpu_times_total(): CpuTimes;

  /**
   * Returns the CPU times for each logical CPU in the system.
   */
  cpu_times_per_cpu(): CpuTimes[];

  /**
   * Calculates the delta time between two time counters snapshots.
   */
  cpu_times_delta(before: CpuTimes, after: CpuTimes): CpuTimes;

  /**
   * Calculates the sum of all CPU times.
   */
  cpu_times_sum(cpu_times: CpuTimes): number;

  /**
   * Calculates the utilization ratio of the CPU,
   * from the given time difference.
   */
  cpu_utilization_ratio(cpu_times: CpuTimes): number;

  /**
   * Reads the frequencies for each CPU.
   */
  cpu_freqs(): CpuFreq[];

  /**
   * Calculates the average frequency from the array of per-CPU frequencies.
   */
  cpu_freqs_average(cpu_freqs: CpuFreq[]): CpuFreq;

  /**
   * Estimates the system-wide CPU frequencies in MHz.
   */
  cpu_freq_system(): CpuFreq;

  /**
   * Return statistics about system memory usage in bytes.
   */
  system_virtual_memory(): SystemVirtualMemory;

  /**
   * Return statistics about system swap memory in bytes.
   */
  system_swap_memory(): SystemSwapMemory;

  /**
   * Gets the ID of the current process.
   */
  get_pid(): number;

  /**
   * Checks if a process ID exists.
   */
  pid_exists(pid: number): boolean;

  /**
   * Get a list of running PIDs.
   */
  list_pids(): number[];

  /**
   * Gets the PID of the parent process.
   */
  get_proc_parent_pid(pid: number): number;

  /**
   * Gets the process' name.
   */
  get_proc_name(pid: number): string;

  /**
   * Gets the process' executable's full path.
   */
  get_proc_exe(pid: number): string;

  /**
   * Gets the process' current working directory.
   */
  get_proc_cwd(pid: number): string;

  /**
   * List of command line arguments for a process.
   */
  get_proc_cmdline(pid: number): string[];

  /**
   * Gets the process environment variables.
   */
  get_proc_environ(pid: number): Record<string, string>;

  /**
   * Reads the memory information of a process.
   */
  get_proc_memory_info(pid: number): ProcessMemoryInfo;

  /**
   * Reads the process' usage of CPU time.
   */
  get_proc_cpu_times(pid: number): ProcessCpuTimes;

  /**
   * Calculates the difference in CPU times between two measurements.
   */
  get_proc_cpu_times_delta(
    before: ProcessCpuTimes,
    after: ProcessCpuTimes,
  ): ProcessCpuTimes;

  /**
   * Calculates the total sum of CPU time spent by a process.
   */
  get_proc_cpu_times_sum(cpu_times: ProcessCpuTimes): number;
}
