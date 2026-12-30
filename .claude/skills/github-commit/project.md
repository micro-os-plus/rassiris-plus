# Commit — Felix C-256 Simulator Rules

The rules of the `github-commit` skill that are specific to this
project. They extend `SKILL.md`, and take precedence where they differ.

## Branch and Remote

- The remote `origin` is the public repository
  `micro-os-plus/rassiris-plus`, and `master` is its only branch.
- Commit on the current branch, including `master`. This replaces
  "Branches" in `SKILL.md`, which names a separate development branch;
  this project does not have one.
- Push only when the user asks. Before a push, list the commits, and the
  files that it would publish for the first time:

  ```sh
  git log --oneline origin/master..HEAD
  git diff --name-only --diff-filter=A origin/master HEAD
  ```

## GitHub Issues

The rules of `SKILL.md` apply, with the repository
`micro-os-plus/rassiris-plus`: an issue is required only for a commit that
fixes a finding of a review.

## Before the Commit

- Run the tests listed under "Tests" in `.github/skills/project.md`.
- Check "Files Not to Commit" there.

## Message

- A small or obvious change needs only the subject, and most of the
  others need one or two lines of body.
- For a change in the behaviour of the simulated machine, give the page
  of the book that justifies it.
