# EXP-014 · Worker CPU and guest calls

Start with the prebuilt Android dependencies from platform/android.
Use the normal offline Gradle flags from the Android build instructions.
Build assembleProfile -Ptimings -PdxProbe=pc. Use the measure launch,
direct game selection, overlay, 1280×1024, 60 Hz guest and 47 s intro
in [the existing protocol](../PROFILING.md). Compare assembleProfile
-Ptimings and normal Debug controls. Keep the two separate.

dx_probe.py compiles a private copy of JIT.cpp with the exact compiler
arguments from pinned FEX Ninja and links the one object ahead of its
archive. The original source and archive stay intact. Record final host
ranges at translation, with the fragment entry RIP. Match against mapped PE
bases and SizeOfImage at InitializeModule. No symbol server or code dumps.

dx_probe.cpp samples the guest worker with CLOCK_THREAD_CPUTIME_ID.
The handler only appends interrupted PCs to a fixed atomic ring. The OS
delivered about 250 samples per CPU second despite a requested 1.703 ms
period. Divide actual CPU time by actual sample count. Report complete
intervals inside the 47 s window. Only matches inside generated code
count toward guest modules. Host callbacks, dispatcher code, compilation
and waits do not inherit their caller's RIP. Timer tick bias, delayed
delivery and finite sample size limit accuracy. Fragment-level attribution
assumes stable image mappings. Restrict to direct single-process runs
without module turnover or cache recycling during the observation.

Run python3 -B platform/android/dx_summary.py build/android/perf/PC14a
and stage_summary.py --intro on the same folder. CPU estimates and the
wall-clock scopes are separate. Do not sum overlapping durations.

Use -PdxProbe=com separately for API evidence. Collect external callers,
check the stack's this pointer and vtable target against the entered code.
Only directly readable guest RAM words are eligible. No guest patch or
substitution. A match is a method entry, not proof of successful return.
Do not use the call observer for timing conclusions.
COM14a initially required the table itself inside the PE. It found
QueryInterface and CreateDevice but missed device draws. COM14b also
accepts guest heap tables with an IUnknown entry pointing into DX. This
recovered the draw calls. Identify tables from full GUID, method sequence
and DP2 corroboration. Do not interpret Surface7 slot 25 as a device draw.
The final observer restricts GUID output to known full IIDs because other
interfaces can use slot 4 for callbacks. The observation path spills and
restores registers at FEX entry points and never changes RIP or guest
memory. Use the plain PC variant to avoid per-entry profiling costs.

COM14b APK dx14com2.apk SHA256 d82376ae66a564b73dcb54a8e98bc9c5922bfaaabbd1fbf39d472ea6c26af952.
COM14a is excluded from counts. Run test_dx_summary.py and
test_intro_summary.py to check complete intervals, denominator, missing
hits, cache turnover and exclusion of the idle tail.
## Positive and negative controls

On emulator-5580, run C:\PORTTEST\DEMO3D.EXE via the Profile selector
with still and still hal. Use the exported SetupActivity after writing the
selector in the debug-signed package. The COM observer recorded
IDirect3D7 and TnLHAL in av15/com15/10125.log and IDirect3D7 and HAL
in 10226.log, agreeing with DEMO3D's own independent device log. One
steady sample contained 1,020 XYZ and 60 XYZRHW for 1,080 indexed calls,
so the all-XYZRHW game result is not a constant classifier. The AVD was
restored after exit. Debug, unsigned Release and Profile without timings
contained none of the sampling, method or stage markers.
## SDK interface names

Use python3 -B platform/android/dx_summary.py build/android/perf/COM15
--device7 027f9c30 for this trace. Inspect each new run first. The address
is process-specific. Decode the confirmed table with tools/arm64_dx.py
and sdk/dx/d3d.itf. Reject a table lacking scene and draw calls. Four
analyzer tests and two window tests pass. PC15abc reported no cache clears
or in-window image turnover. The analyzer rejects changes in later samples.
