---
name: backport-recent-patches
description: Find recent commits suitable for backporting to a release branch (such as dev-3.2), from main or from a newer release branch, and cherry-pick them oldest to newest onto a local branch. Use when asked to backport recent patches, catch a release branch up with main or with a newer release branch, or decide which recent PRs should be backported.
argument-hint: [target-branch] [source-branch] [how-far-back]
---

Backport recent changes from a source branch to an older, supported release
branch.

Arguments: `$ARGUMENTS`, all optional. Tell them apart by form: branch names
are `main` or `dev-X.Y`; anything else is how far back to look.
- Target: the release branch to backport to. If omitted, use the current
  release branch: the supported one per @SECURITY.md, normally the highest
  `dev-X.Y`.
- Source: the branch to backport from. If omitted, use `main` when the target
  is the current release branch, otherwise use the current release branch.
  Older branches get a shrinking subset of fixes, never anything that the
  current release branch did not get.
- How far back in the source to look, as a PR, commit, or date. If omitted,
  look back to where the target diverged from the source.

## Ground rules

- Backport by `git cherry-pick`, one commit per PR, in the order that the PRs
  were merged to the source, oldest first.
- If a cherry-pick is not clean, make the smallest fixup that gives a clean
  merge and a correct fix. Never do anything resembling a rewrite or
  reimplementation of the patch.
- Keep the original commit message and author. Do not use `-x`.
- Work on a new local branch off the tip of the target. Never push or open a
  PR.
- A backport should match what was merged to main. If you notice a bug in the
  original patch, do not fix it in the backport. Report it, so it can be fixed
  in main first.

## Steps and checklist

- [ ] Fetch, and make sure you are looking at the current tips of the source
      and target in the canonical repo, not a stale fork or local copy.
- [ ] List all the candidates (see "Finding the candidates").
- [ ] Triage every one of them into the categories below. Read the actual
      diffs, not only the subject lines.
- [ ] Ask about all the patches that need a decision in one batch, before
      starting to cherry-pick, since order matters and a late "yes" to an
      early patch is awkward to insert.
- [ ] Show the user the ordered list to pick, and the list to skip with a
      short reason for each.
- [ ] Cherry-pick in order, stopping at the first conflict.
- [ ] Verify (see below).
- [ ] Summarize: what was backported, what was skipped and why, any fixups
      made, test results, and any problems noticed in main.

## Finding the candidates

The candidates are all commits in the source that are not in the target, not
only those newer than the last one that was backported. There is no single
"start here" commit. An earlier round may have backported a recent bug fix
while holding back an older feature until it had spent more time in main, and
that feature may be ready now.

List the commits in the source whose PR number is not in the target, oldest
first:
```
T=upstream/dev-3.2
S=upstream/main
BASE=$(git merge-base $S $T)
git log --format=%s $BASE..$T | grep -oE '\(#[0-9]+\)$' | sort -u > ported.txt
git log --reverse --date=short --format='%h %cd %s' $BASE..$S | grep -vFf ported.txt
```
(If `ported.txt` is empty, nothing has been backported yet and every commit is
a candidate.) When the source is a release branch, `%cd` is when the commit
was backported there, not when it was merged to main; use `%ad` or check main
for the latter. Commits there with no PR number, such as version bumps and
release notes, belong only to that branch.

Find the newest PR that is in both branches, and use it to divide the list:

- Newer than that: triage every commit.
- Older than that: these were passed over before, some permanently and some
  only for the time being. Look for the ones that were probably deferred
  (mainly safe, additive features), and for fixes that seem to have been
  overlooked. Present them as a separate group, and don't belabor the ones
  that clearly belong only in newer branches.

## Triage

How long a patch has been in main matters for features, but not for fixes:

- True bug fixes and security fixes should be backported according to the
  rules below, even if they were merged to main very recently.
- For safe, additive features, always ask whether to backport. Say when each
  one was merged to main and how many days ago that was, so the user can judge
  whether it has had enough time in main to be trusted. "Not yet" is a normal
  answer. Report those as deferred, not rejected, so that they are
  reconsidered next time.

If in doubt about which category a PR belongs to, ask before proceeding.

**High priority: just do it and move on to the next one**

- Pure bug fixes or security fixes that cherry-pick cleanly or need only very
  minor changes.
- Security fixes that add new safeguards against corrupt or malicious input,
  if they cherry-pick cleanly and affect only the component (such as one file
  format reader) they are meant to fix. This is so even if they are large,
  newly reject some input, or report errors at a different time.
- Changes to tests, CI, reference output, developer docs, and SECURITY.md that
  also apply to the target.
- New versions of dependencies that we build locally or test against, as long
  as the minimum required versions do not change.

**Medium priority: try it, but have the user review the patch before
committing and moving on to the next one**

- Important bug fixes that require more extensive fixups.
- Bug fixes that might have minor behavior changes unrelated to the bug.

If a medium priority patch cherry-picks cleanly, it is identical to what is in
the source, so it is enough to describe the concern in the batch of questions
and let the user choose among backport, review first, or skip.

**Ask first, patch by patch, before doing the backport**

- Minor features or improvements that are purely additive, localized, and low
  risk: no change in behavior and no risk unless the new feature is invoked.
  For example, support for a new platform guarded by `#ifdef`, or new
  non-virtual overloads in a public class. Include how long it has been in
  main.
- Renamed public macros, if the old names remain as working aliases.
- Features that present any risk or instability, or could affect users who are
  not intentionally using the new feature. For example, a plugin that newly
  claims some inputs, taking them from another plugin.

**Skip entirely**

- Fixes for bugs that are not present in the target.
- Patches that would need substantial rewrites.
- Patches that remove or change existing public API, or could break ABI or link
  compatibility.
- Anything obviously meant only for future releases: raises minimum
  dependencies, deprecates features, or changes behavior in important ways.
- Updates to the source's CHANGES.md. Release notes for the target are written
  when its release is prepared.

## Hints

- Verify any claim that a patch is "purely additive" by reading its diff for
  edits to existing functions. A patch that adds an overload may also alter
  its siblings. Pay particular attention to assertions that change from
  debug-only (such as `*_DASSERT`) to ones that abort in release builds, too
  (such as `*_CONTRACT_ASSERT`). Tell the user what you find.
- Check which PRs are already in the target by looking for the `(#NNNN)` in
  its commit subjects. Hashes differ after a cherry-pick.
- To predict conflicts without touching the working tree (needs git 2.40+):
  ```
  git merge-tree --write-tree --name-only --merge-base=COMMIT^ TARGET COMMIT
  ```
  This tests each commit alone. Many of the conflicts it reports disappear
  when the earlier commits are picked first, so don't skip a patch or ask
  about it merely because of a conflict reported here.
- A patch that only moves or reorganizes developer docs may be worth
  backporting because later fixes edit those files in their new location.
- When resolving conflicts in `.github/workflows/ci.yml`, keep the target's
  own set of jobs and its own ABI-check baseline, and take only the change
  that the patch was intended to make.
- If a patch uses a macro or utility function introduced by a PR that is being
  skipped, that is a conflict too, even if git reports none.
- Some patches touch `.agents/skills`, which an agent's sandbox may protect
  from writing. A branch switch or cherry-pick can then be left half done.
  Check `git status` afterward.
- If @docs/dev/RELEASING.md describes a "soft freeze" before monthly releases
  (backport only important bug fixes), and we are in that window, remind the
  user.

## Verification

- `git cherry SOURCE BACKPORT_BRANCH TARGET` marks with `+` the commits that
  are not patch-identical to the source. These should be only the ones you
  fixed up.
- Check that the diff of the public headers (under `src/include/`) versus the
  target has no API or ABI changes.
- Build, install, and run the full testsuite once, after all the cherry-picks.
  Use a separate build directory and install prefix, so as not to disturb the
  user's build of main. Put the build directory directly under the top of the
  repo (for example, `build-backport/`), because some reference output assumes
  that relative path. Put the install prefix outside the build directory,
  because some tests that walk the filesystem fail otherwise. Install before
  testing, because some tests use installed files or build a small project
  against the installed library.
- Afterward, check that `git status` shows no modified or deleted tracked
  files.
- If any tests fail, find out whether they also fail in the target without
  the backports before blaming a patch.
