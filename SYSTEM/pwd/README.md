# pwd (native ARM64)

`pwd` prints the caller's current data directory; `pwd -x` prints its current
execution directory. Both are inherited at fork. This command queries IOMan
through the native directory snapshot adapter. It does not infer a pathname
from host state. Use shell builtins `chd path` and `chx path` to change the
shell's directories; a child command cannot change its parent's values.
