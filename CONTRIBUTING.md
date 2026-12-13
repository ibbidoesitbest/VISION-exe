# VISION.exe — Team GitHub Workflow Guide

## 1. One-Time Setup (Mustafa & Ibrahim)
1. Open the main `VISION-exe` repository and click **Fork** (top right) → **Create fork**.
2. Clone **your own fork** to your laptop:
   ```bash
   git clone https://github.com/YOUR-USERNAME/VISION-exe.git
   cd VISION-exe
   ```
3. Create a feature branch for your module:
   - Mustafa: `git checkout -b feature/memory-alloc` (Week 1) / `feature/deadlock-rag` (Week 2)
   - Ibrahim: `git checkout -b feature/thread-sync`

*(Zeeniya works directly on branches in the main repo, e.g., `git checkout -b feature/cpu-scheduling`.)*

---

## 2. Mon–Sat: Working & Committing (2–3 Times a Week)
1. **Only edit your own files** (do not touch `main.cpp`, `types.h`, `ui_theme.h`, or another teammate's module).
2. **Test compile** before committing:
   ```bash
   g++ -std=c++20 -pthread src/*.cpp -Iinclude -o vision
   ```
3. **Commit in small chunks** as you finish each sub-feature (do not wait to dump everything at once):
   ```bash
   git add .
   git commit -m "feat(module): short description of what you added"
   git push origin YOUR-BRANCH-NAME
   ```

---

## 3. Every Sunday: Pull Request & Merge Day
1. **Open a Pull Request:** Go to your fork on GitHub → click **Contribute → Open pull request** to send your branch to the main `VISION-exe` `main` branch.
2. **Peer Review:** Another teammate opens the PR, checks **Files changed**, and leaves a short review comment (e.g., *"Compiled and tested, looks good"*).
3. **Merge:** Click **Merge pull request** using the default **Create a merge commit** option. *(Do NOT use "Squash and merge"—keeping individual commits visible protects our 25% GitHub grade.)*

---

## 4. Before Starting the Next Week: Sync Your Fork
Always grab everyone's Sunday merges before writing new code:
1. Go to your fork on GitHub and click **Sync fork → Update branch**.
2. In your laptop's terminal, pull the latest `main`:
   ```bash
   git checkout main
   git pull origin main
   ```
3. Start your new branch (or merge `main` into your current branch) and continue coding.
