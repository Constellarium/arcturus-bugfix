# safe-to-delete

Files from `prerequisites/` that no build needs: unknown files, duplicates and
other versions of toolchain files, and the folders left over after sorting
(old kit folders, emptied release folders, etc.) Their path under `prerequisites/` is kept,
so names do not collide. Arcturus executables will never end up here, unless a duplicate is pulled.
The sorter never looks in here; delete this folder's contents whenever you like.
