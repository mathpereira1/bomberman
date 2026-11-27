# Ubuntu: GCC RISC-V (xPack 15.2.0-1)

```sh
sudo apt update && sudo apt install -y python3-pil curl
V=15.2.0-1; D=~/.local/xPacks/riscv-none-elf-gcc
mkdir -p $D && curl -L https://github.com/xpack-dev-tools/riscv-none-elf-gcc-xpack/releases/download/v$V/xpack-riscv-none-elf-gcc-$V-linux-x64.tar.gz | tar -xz -C $D && mv $D/xpack-riscv-none-elf-gcc-$V $D/$V
echo "export CROSS_COMPILE=$D/$V/bin/riscv-none-elf-" >> ~/.bashrc && source ~/.bashrc
${CROSS_COMPILE}gcc --version   # deve mostrar 15.2.0
```

Rodar (na pasta riscplay-studio):

```sh
python3 games/bomberman/tools/build.py && python3 server.py
```

Abra o endereço com `#key=` mostrado no terminal e escolha **PROJETO → Bomberman**.
