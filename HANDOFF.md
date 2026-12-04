## 方案（决定）
用户 m02562「操作按钮遮挡了图片，换个地方显示；要支持svg格式」并要求静默测试（skill silent-testing）。两项均已实现并经离屏 `--shot` 截图（m02843）验证；现在做文档/版本/发版收尾。

## 已完成（代码与验证）
- SVG：`third_party/nanosvg/{nanosvg.h,nanosvgrast.h}`（zlib，88,980+39,398 B）；`src/svgrender.h/.cpp` 用 nanosvg 解析 + `nsvgRasterize` 栅格化为非预乘 RGBA → 转预乘 BGRA 填 `DecodedImage`；`src/loader.cpp:4` 加 include，`kExtensions` 加 `.svg`（共 46 种，关联自动覆盖），`Loader::Decode()` 加 SVG 分支（kLevelFull 原尺寸、thumb 长边 256、其余 fit）。
- **刚修掉遗留 bug**：`src/loader.cpp` SVG 分支里 kLevelThumb 强制 `out.w = out.h = kThumbLongSide` 会拉伸非方形 SVG 缩略图，已删除这两行（RenderSvg 返回等比 w/h）。
- 布局：`src/app.cpp` `AreaRect()` 底部预留 `(44+30)*s+24*s`（全屏时不预留）；`DrawBottomBar()` / `DrawInfoPill()` 的 y 相应下移到预留区；`ShowOpenDialog()` 过滤器加 `*.svg`、`*.braw`；Fit/缩放/平移共用 AreaRect。截图 m02843 显示按钮栏与信息胶囊都在图片下方，不再遮挡；800×600 SVG 图形正确显示（`<text>` 因 nanosvg 限制不渲染）。
- 构建脚本 `build.ps1` 的 `$bt` 已从失效的 `D:\DevTools\VS2022BuildTools` 改到 `D:\Program Files\VS2022BuildTools`。
- 静默验证：全部走 `--shot` 离屏 PNG + Stop-Process 自己启动的 seesee，无窗口/焦点/合成输入/截屏。

## 当前进度（接下来）
1. 更新 `docs/03-ui-spec.md`（新增 SVG/布局小节，改 §4.2/4.3）、`docs/01-requirements.md`（R7 + R19）、`docs/02-roadmap.md`、`README.md`（格式列表、45→46）。
2. 版本 0.4.2：`CMakeLists.txt` 已改为 `project(seesee VERSION 0.4.2 ...)`（刚完成，本条写入前确认）；待改 `resources/seesee.rc` 的 4 处 `0,4,1,0`/`0.4.1.0`（必须保 UTF-8 BOM）与 `src/app.cpp:2527` 关于页 `L" 0.4.1"` → `L" 0.4.2"`。
3. 重新构建（用 `D:\Program Files\VS2022BuildTools` 环境；`cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_MAKE_PROGRAM=<ninja>`），复跑 `--shot` 验证 SVG 缩略图修复与整体布局。
4. commit / push / tag v0.4.2 / GitHub Release；present exe 与截图，汇报用户。
