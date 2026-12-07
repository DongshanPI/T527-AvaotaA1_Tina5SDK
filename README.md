# T527-AvaotaA1 Tina 5.0 SDK Overlay

**T527-AvaotaA1 (v1.7)** 的 Tina 5.0 SDK（`T527_Tina5.0_AIOT_V1.0`）板级适配 Overlay 仓库。

## 使用步骤

在解压后的 SDK 根目录（含 `.repo/`）下执行：

```bash
cd /path/to/T527_Tina5.0_SDK

git clone https://github.com/DongshanPI/T527-AvaotaA1_Tina5SDK.git ../T527-AvaotaA1_Tina5SDK
../T527-AvaotaA1_Tina5SDK/scripts/apply_overlay.sh "$PWD"

source build/envsetup.sh
./build.sh config   # 依次选择 linux -> buildroot -> t527 -> demo_linux_aiot -> default -> linux-5.15
./build.sh
./build.sh pack
```

打包产物位于 `out/t527_linux_demo_linux_aiot_uart0.img`。

> 说明：`scripts/apply_overlay.sh` 默认不执行删除操作；如需删除，请先检查 `meta/delete_list.txt` 后再运行 `scripts/apply_deletes.sh "$PWD"`。
