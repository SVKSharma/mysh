# Examples

`demo.sh` runs a scripted smoke demo:

```bash
./examples/demo.sh
```

It builds `./mysh` if needed, uses a temporary `HOME`, then runs:

```text
pwd
cd src
ls -l | grep .c | wc -l
cd ..
echo first > demo.txt
echo second >> demo.txt
cat demo.txt
sleep 5 &
jobs
sysmon
history
exit
```

## Three-minute live demo

Use this order for the presentation:

```text
pwd
cd src
ls -l | grep .c | wc -l
cd ..
echo first > demo.txt
echo second >> demo.txt
cat demo.txt
sleep 30 &
jobs
sysmon
history
history -t
!!
exit
```

Then, in a real terminal (the Ctrl+Z path needs one):

```text
sleep 100        # press Ctrl+Z
jobs
bg
jobs
fg
# press Ctrl+C
echo $?
```

In a second terminal, prove the children exist and that none are zombies:

```bash
ps -o pid,ppid,stat,cmd --ppid <mysh-pid>
```

Expected talking points:

- `cd` changes the prompt itself, so it must be a builtin.
- `ls | grep | wc` is three processes and two pipes.
- `>` truncates and `>>` appends.
- `sleep 30 &` returns immediately; `jobs` shows it.
- `sysmon` reads live `/proc`; CPU% comes from two samples.
- `!!` prints the command it expanded.
- `Ctrl+Z` stops the child, `bg` resumes it in the background, `fg` brings it
  back, and `Ctrl+C` gives status 130.
