New-Item -ItemType SymbolicLink -Path "C:\tmp\my_os" -Target "\\wsl.localhost\Ubuntu-22.04\home\sun\workspace\my_os" -Force
Write-Host "Symlink created at C:\tmp\my_os -> \\wsl.localhost\Ubuntu-22.04\home\sun\workspace\my_os"
