"""Remove old Aurora build artifacts while preserving the newest usable ISO."""
import json
import os
from urllib.request import Request, urlopen


def cleanup(request, log=print):
    artifacts = []
    page = 1
    while True:
        batch = request("GET", f"/actions/artifacts?per_page=100&page={page}")["artifacts"]
        artifacts.extend(batch)
        if len(batch) < 100:
            break
        page += 1
    aurora = [a for a in artifacts if a["name"].startswith("AuroraOS-")]
    usable = [a for a in aurora if not a["expired"]]
    keep = max(usable, key=lambda a: (a["created_at"], a["id"])) if usable else None
    if keep:
        log(f'Preserving artifact {keep["id"]} ({keep["name"]}), run {keep["workflow_run"]["id"]}')
    deleted = 0
    freed = 0
    for artifact in aurora:
        if keep and artifact["id"] == keep["id"]:
            continue
        request("DELETE", f'/actions/artifacts/{artifact["id"]}')
        deleted += 1
        freed += artifact["size_in_bytes"]
    log(f"Removed {deleted} old Aurora artifacts ({freed} bytes).")
    return keep["id"] if keep else None, deleted, freed


def main():
    base = os.environ["GITHUB_API_URL"] + "/repos/" + os.environ["GITHUB_REPOSITORY"]
    token = os.environ["GITHUB_TOKEN"]

    def request(method, path):
        req = Request(base + path, method=method, headers={
            "Authorization": "Bearer " + token,
            "Accept": "application/vnd.github+json",
            "X-GitHub-Api-Version": "2022-11-28",
        })
        with urlopen(req, timeout=60) as response:
            body = response.read()
            return json.loads(body) if body else None

    cleanup(request)


if __name__ == "__main__":
    main()
