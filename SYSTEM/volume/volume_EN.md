# volume

Read or set the master audio output level shared by all `/snd` streams.

## Usage

```text
volume [0-100]
```

## Options

| Option | Description |
|--------|-------------|
| `(none)` | This command accepts no options; pass an integer from `0` to `100` to set the master volume. |

## Description

`volume` opens `/snd` and queries or updates the master output level (`Q9A_SS_SND_MASTER`). When called without arguments, it displays the current master volume percentage. When called with a value between `0` and `100`, it sets the master volume and prints the resulting level.

## Examples

```text
volume
volume 75
volume 0
```
