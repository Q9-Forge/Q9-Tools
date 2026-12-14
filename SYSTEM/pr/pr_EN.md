# pr

Paginate and print text files with page headers.

## Usage

```
pr [<opts>] {<path> [<opts>]}
```

## Options

| Option | Description |
| --- | --- |
| `-t` | Omit page header lines (`Page <n>` and custom title). |
| `-f` | Omit form-feed characters between pages. |
| `-p=<num>` | Set the number of lines per page (default: `66`; `0` disables paging). |
| `-u=<title>` | Print `<title>` beneath the page number in each page header. |
| `-z` | Read file names from standard input, one per line. |
| `-z=<path>` | Read file names from `<path>`, one per line. |
| `-?` | Display the usage summary and exit. |

## Description

`pr` reads one or more text files and writes them to standard output formatted into pages. By default, each page begins with a page number header and pages are separated by form-feed characters every 66 lines. Page length, headers, titles, and form feeds can be adjusted via options, and file lists can be supplied with `-z`.

## Examples

```
pr notes.txt
pr -p=40 -u="System Log" /dd/log.txt
pr -t -f -z=files.txt
```
