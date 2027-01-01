# Keeps this build ahead of everything else on the PC. Started once, in the
# background, by the packaging job. Only programs that the GitHub runner itself
# started are changed, and the runner stops this script when the job ends.
$ErrorActionPreference = 'SilentlyContinue'
$self = Get-CimInstance Win32_Process -Filter "ProcessId=$PID"
$worker = $self
while ($worker -and $worker.Name -ne 'Runner.Worker.exe') {
    $worker = Get-CimInstance Win32_Process -Filter "ProcessId=$($worker.ParentProcessId)"
}
if (!$worker) { Write-Output 'No GitHub runner found above this script.'; exit 0 }
$high = [System.Diagnostics.ProcessPriorityClass]::High
# The runner has to keep answering GitHub while every core is busy.
foreach ($id in @($worker.ProcessId, $worker.ParentProcessId)) { (Get-Process -Id $id).PriorityClass = $high }
while (Get-Process -Id $worker.ProcessId) {
    $children = @{}
    foreach ($p in Get-CimInstance Win32_Process -Property ProcessId,ParentProcessId,CreationDate) {
        $parent = [int]$p.ParentProcessId
        if (!$children.ContainsKey($parent)) { $children[$parent] = New-Object System.Collections.ArrayList }
        [void]$children[$parent].Add($p)
    }
    $queue = New-Object System.Collections.Queue
    $queue.Enqueue($worker)
    while ($queue.Count -gt 0) {
        $from = $queue.Dequeue()
        foreach ($p in $children[[int]$from.ProcessId]) {
            # Windows reuses numbers. A real child is younger than its parent.
            if ($p.ProcessId -eq $PID -or $p.CreationDate -lt $from.CreationDate) { continue }
            $queue.Enqueue($p)
            $run = Get-Process -Id $p.ProcessId
            if ($run -and $run.PriorityClass -ne $high) { $run.PriorityClass = $high }
        }
    }
    Start-Sleep -Seconds 8
}
