<div align="center">
  <img src="docs/assets/utopiapm-logo.svg" width="400">

  # Utopia Package Manager 

  📂 Universal Package Manager for Utopia Linux.




  [![Performance](https://img.shields.io/badge/⚡️-blazing_fast-blue?style=for-the-badge)]()
  [![License: AGPL-3.0](https://img.shields.io/badge/license-AGPL--3.0-blue?style=for-the-badge)](https://codeberg.org/titago/partix/src/branch/main/LICENSE)
  [![clang++](https://img.shields.io/badge/Clang++-%F0%9F%90%89-red?style=for-the-badge&logo=clang++&logoColor=white)](https://clang.llvm.org/)

  </div>

  ---

  ## 📋 Table of Contents

  1. [Features](#features)  
  2. [Status & Roadmap](#status--roadmap)  
  3. [Installation](#installation)  
  4. [Contributing](#contributing)  
  5. [License](#license)

  ---

  ## ✨ Features <a id="features"></a>

  - 🔹 **Intuitive CLI** — context‑aware help and suggestions  
  - ⚡ **Blazing performance** — instant package installation
  - 🎨 **Clean output** — colorized, structured, and easy to parse
  - 🔒 **Memory-Safe** — Code always checks
  - 🌐 **Cross‑platform** — support almost all Linux distributions and architectures

  ---

  ## 📊 Status & Roadmap <a id="status--roadmap"></a>

  | Feature                                      | Status | Notes                                |
  |----------------------------------------------|:------:|--------------------------------------|
  |  Arguments                            |   ✓    |  All arguments added and testing               |
  |  Package downloading                           |   ✓    |  Added minimal test downloading...          |
  |  Package install (bin)                   |   ✓   |  Added minimal test installation                        |
  |  Package compiling                    |   ✗    |  Add soon...                |
  |  Package removing                       |   ✗    |  Add soon....      |
  |  Package update                 |   ✗    |   Planning                         |
  |  Repositories                               |   ✗    |  Planning...          |
  |  Mirrors                               |   ✗    |  Planning....               |
  |  Configuration                               |   ✗    |  Add soon....                              |

  ---

  ## 🚀 Installation <a id="installation"></a>
  <!--
  /*
  ### ⚙️ From crates.io

  ```fish
  cargo install partix
  ```
  -->

  ### 🏗️ Building from source

  #### Install clang (if missing)

  #### Clone repo
  ```fish
  git clone https://codeberg.org/titago/UtopiaPM.git
  ```
  ```fish
  cd UtopiaPM && mkdir build && cd build
  ```
  #### Compiling
  ```fish
  cmake -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr ..    
  ```
  ```fish
  make
  ```

  ---

  ## 🤝 Contributing <a id="contributing"></a>

  We welcome contributions! Please:

      ⭐️ Star the repo

      🍴 Fork & create a branch (feature/xyz)

      📝 Add tests & documentation

      🔀 Open a Pull Request

---

## 📄 License <a id="license"></a>

    This project is licensed under the AGPL-3.0 License.
    See LICENSE for details.