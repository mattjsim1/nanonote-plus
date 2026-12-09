# Making a release

GitHub builds the `.deb` and `.rpm` packages when a version tag is pushed.

1. Set the new version in `CMakeLists.txt` (the `VERSION` line near the top).
2. Commit and push.
3. Tag the commit and push the tag:

    ```
    git tag x.y.z
    git push origin x.y.z
    ```

4. Wait for the `tag` workflow to finish on the Actions tab. It creates a draft release with the packages attached.
5. On the Releases page, open the draft, write what changed in the description, and click "Publish release".
