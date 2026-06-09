/^CORE_SRCS =/{flag=1}
flag{
    line=$0
    cont=(line ~ /\\$/)
    gsub(/\\/,"",line)
    gsub(/CORE_SRCS =/,"",line)
    gsub(/\$\(KERNEL_DIR\)/,"src/kernel",line)
    gsub(/\$\(DRIVERS_DIR\)/,"src/drivers",line)
    gsub(/\$\(FS_DIR\)/,"src/filesystem",line)
    gsub(/\$\(NET_DIR\)/,"src/networking",line)
    gsub(/\$\(SRC_DIR\)/,"src",line)
    print line
    if(!cont) flag=0
}
