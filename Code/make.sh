function make_kernel() {
    echo "[INFO]building BoesFS-in-Kernel"
    cd BoesFS-in-Kernel/
    make
    cd ..
}

function make_agent() {
    echo "[INFO]building BoesFS-Agent"
    cd BoesFS-Agent/
    make
    cd ..
}

function make_check_module() {
    echo "[INFO]building BoesFS-Check-Module"
    dir="BoesFS-Agent/acl/prog"
    if [ ! -d "$dir" ]; then
    mkdir $dir
    fi
    cp -r BoesFS-Check-Module/acl/* BoesFS-Agent/acl/prog/
    cd BoesFS-Agent/acl/prog/
    LLC=llc CLANG=clang make
    cd -
    dir="BoesFS-Agent/prog"
    if [ ! -d "$dir" ]; then
    mkdir $dir
    fi
    cp -r BoesFS-Check-Module/acl/bpf_helpers.h BoesFS-Agent/prog/
    cp -r BoesFS-Check-Module/acl/ebpf_helper.h BoesFS-Agent/prog/
    cp -r BoesFS-Check-Module/test-prog/* BoesFS-Agent/prog/
    cd -
    LLC=llc CLANG=clang make
    cd -
}

if [ $# == 0 ]
then
    make_kernel
    make_agent
    make_check_module
elif [ $1 == 1 ]
then
    make_kernel
elif [ $1 == 2 ]
then
    make_agent
elif [ $1 == 3 ]
then
    make_check_module
fi


