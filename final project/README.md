# MTH 9815 Treasury dealer simulation

This C++20 project replays seven US Treasuries through a dealer, tracks signed positions and PV01, and sends executions and inventory-adjusted quotes to separate local receivers. It uses the supplied service interfaces. Python launches processes, serves the dashboard and checks results.

On macOS with Clang, Make and Python 3.9 or later, run these commands in the project root.

    make
    make test
    make ui

Open http://127.0.0.1:8080 and click **Start replay**. After completion, press Control-C in Terminal. See [Run instructions](docs/RUN.md) for independent runs and [Testing](docs/TESTING.md) for expected results.

## Reading guide

- [Requirements and design](docs/REQUIREMENTS.md) maps the assignment to code and explains the spread cycles.
- [Strategy evaluation](docs/STRATEGIES.md) distinguishes crossing costs from inventory exposure.
- [Build](docs/BUILD.md), [engineering standards](docs/CODING_STANDARDS.md) and [style](docs/CODING_STYLE.md) describe how to reproduce and extend the code.
- [AI tooling](docs/AI_TOOLING.md) records the development workflow.
- [Run evidence](evidence/) contains compact results. Generate the large files locally with make full.

The course archive supplied the interfaces in tradingsystem/. The implementation is in src/. The GUI is in web/ and scripts/dashboard.py. No live market subscription or database is required.
