# alias

Run `alias` to list the system-wide path aliases. A privileged shell can
define, replace or remove an alias.

```
alias /play /dd/GAMES
dir /play
alias -d play
```

Names are case insensitive and match the first component of an absolute
path. A target may itself start with another alias. IOMan rejects cycles
and chains longer than eight substitutions with error 215. Failed changes
leave existing mappings intact. Definitions are in memory and reset on
reboot. Place recurring definitions in the root startup script.
