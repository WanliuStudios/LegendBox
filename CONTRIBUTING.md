# Contribution guidelines
The LegendBox project welcomes contributions from anyone, as long as some basic guidelines are followed.

## Project scope
LegendBox 的目标是把 **LEGEND（联想启用 Lenovo 之前的品牌）** 机器模拟准确。
因此，与 LEGEND 机型相关的硬件、芯片组、BIOS 行为、外设和整机资料优先；其他
机器上的通用改进也可能被接受，只要它们不破坏 LEGEND 机型的还原度。

## Emulated hardware
In order to accept new emulated hardware or a request thereof, the following criteria must be met:

* A ROM must be available and be added to [our ROM repository](https://github.com/86Box/roms)
* Documentation must be available or it must be feasible to reverse engineer with a reasonable amount of time and effort
* It must be feasible to implement with a reasonable amount of time and effort
* It has to fall inside the project's scope
* The build guide must be updated on any changes to the project's dependencies

## Minimum requirements for a code pull request to be merged

* The author must understand what it actually does and while using AI to assist with coding is fine, pull requests written solely by AI are more likely than not to be rejected
* Our coding style must be followed
* The code must either work well enough right away under the most common reasonable conditions and/or the author be willing to fix any reported bugs
* The code must not introduce any new warnings produced during compilation
* The implementation must be finished, ie. no pull requesting half-done stuff and expecting us to finish it for you
* The code must be technically correct, getting the correct output is not enough - it must be achieved the correct way if at all humanly possible

## License
LegendBox 以 GPLv2 或更高版本发布。所有贡献的代码必须以相同许可证提交，
并且不得删除或修改源文件头部已有的版权与作者信息（它们来自 86Box 项目）。

## Questions
If you're unsure about any aspect of contributing, don't hesitate to get in touch via any of our official communities linked in our [readme](README.md) or [GitHub Discussions](https://github.com/WanliuStudios/LegendBox/discussions).
