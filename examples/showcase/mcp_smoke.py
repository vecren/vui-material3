"""Exercise the real Showcase window through the Vui stdio bridge."""

import argparse
import json
import subprocess
import time
from threading import Timer


class Client:
    def __init__(self, bridge, endpoint, inspect=False):
        if isinstance(endpoint, int):
            mode = "--inspect-port" if inspect else "--port"
            endpoint = str(endpoint)
        else:
            mode = "--inspect" if inspect else "--connect"
        self.process = subprocess.Popen([bridge, mode, endpoint], stdin=subprocess.PIPE, stdout=subprocess.PIPE)
        self.sequence = 0
        self.window = None

    def close(self):
        self.process.stdin.close()
        try:
            if self.process.wait(5):
                raise RuntimeError("Bridge failed")
        except subprocess.TimeoutExpired:
            self.process.kill()
            self.process.wait()
            raise

    def rpc(self, method, **params):
        self.sequence += 1
        params["_meta"] = {
            "io.modelcontextprotocol/protocolVersion": "2026-07-28",
            "io.modelcontextprotocol/clientInfo": {"name": "showcase-test", "version": "1"},
            "io.modelcontextprotocol/clientCapabilities": {},
        }
        request = {"jsonrpc": "2.0", "method": method, "id": self.sequence, "params": params}
        self.process.stdin.write(json.dumps(request).encode() + b"\n")
        self.process.stdin.flush()
        timeout = Timer(10, self.process.kill)
        timeout.start()
        try:
            line = self.process.stdout.readline()
        finally:
            timeout.cancel()
        if not line:
            raise RuntimeError(f"Bridge closed or timed out calling {method}")
        response = json.loads(line)
        assert response["id"] == self.sequence and "error" not in response, response
        return response["result"]

    def call(self, tool, *, error=None, **args):
        if self.window:
            args.setdefault("window", self.window)
        reply = self.rpc("tools/call", name=tool, arguments=args)
        data = reply["structuredContent"]
        if error:
            assert reply.get("isError") and data["error"] == error, data
            return data
        assert not reply.get("isError"), (args, data)
        assert not self.window or self.window == data["window"]
        self.window = data["window"]
        return data

    def snapshot(self, inspect=False, limit=128):
        tool = "debug_inspect" if inspect else "ui_snapshot"
        result = self.call(tool, limit=limit)
        part = result
        while part["truncated"]:
            part = self.call(tool, cursor=part["cursor"])
            assert part["sample"] == result["sample"]
            result["nodes"].extend(part["nodes"])
            if inspect:
                result["layout"].extend(part["layout"])
        assert len(result["nodes"]) == result["matched"]
        return result

    def activate(self, node, *conditions):
        args = {"ref": node["ref"], "action": "activate"}
        if conditions:
            args["expect"] = {"all": conditions}
        result = self.call("ui_act", **args)
        assert result["handled"] and result["sample"] != result["barrier"]
        return result["nodes"]

    def reveal(self, label):
        deadline = time.monotonic() + 8
        previous = set()
        for _ in range(22):
            nodes = self.snapshot()["nodes"]
            matches = [n for n in nodes if n["label"] == label and n["role"] == "button"]
            if matches:
                assert len(matches) == 1, label
                return matches[0]
            position = tuple((n["label"], tuple(n["bounds"])) for n in nodes if n["label"])
            assert position not in previous and time.monotonic() < deadline, ("no progress", label, position)
            previous.add(position)
            areas = [n for n in nodes if "scrollForward" in n["actions"]]
            assert len(areas) == 1, ("scroll scope", areas)
            result = self.call("ui_act", ref=areas[0]["ref"], action="scrollForward")
            assert result["handled"]
        raise AssertionError(f"Could not reveal {label} in the scroll budget")


def condition(role, label, count=1, **state):
    result = {"match": {"role": role, "label": label}, "count": count}
    if state:
        result["state"] = state
    return result


def check_inspection(inspector, window):
    tools = {t["name"] for t in inspector.rpc("tools/list")["tools"]}
    assert tools == {"debug_inspect"}, tools
    # A semantic acknowledgment can precede the first completed frame.
    deadline = time.monotonic() + 5
    while True:
        inspected = inspector.snapshot(inspect=True, limit=32)
        frame = inspected["frame"]
        if frame and frame["surfaceGeneration"] == inspected["surface"]["generation"]:
            break
        if time.monotonic() >= deadline:
            raise AssertionError(("No completed frame for the live surface", frame, inspected["surface"]))
        time.sleep(0.025)
    assert inspected["window"] == window
    assert all("ref" not in n for n in inspected["nodes"])
    objects = {n["object"] for n in inspected["layout"]}
    assert objects and all(n["object"] in objects for n in inspected["nodes"])
    print(f"Inspector checked {len(objects)} layout nodes, latest completed frame {frame['id']}")


def exercise(ui, inspector):
    tools = {t["name"] for t in ui.rpc("tools/list")["tools"]}
    assert tools == {"ui_act", "ui_snapshot", "ui_wait"}, tools
    home = ui.snapshot(limit=3)
    assert home["truncated"] and len(home["nodes"]) > 3
    ui.call("ui_snapshot", cursor=home["cursor"], error="stale_cursor")
    ui.call("ui_wait", expect={"all": [{"match": {"role": "button"}}]}, error="ambiguous")
    dialog = ui.reveal("Dialog")
    ui.activate(dialog, condition("button", "Remove favorite"))
    ui.call("ui_act", ref=dialog["ref"], action="activate", error="stale_ref")
    edit = ui.reveal("Edit notifications")
    background = ui.call("ui_snapshot", match={"role": "button", "label": "Keyboard shortcuts"})
    assert background["matched"] == 1
    modal = condition("dialog", "Notification settings")
    ui.activate(edit, modal)
    ui.call("ui_act", ref=background["nodes"][0]["ref"], action="activate", error="stale_ref")
    if inspector:
        check_inspection(inspector, ui.window)
    save = condition("button", "Save settings", enabled=True)
    save["match"]["within"] = modal["match"]
    button = ui.call("ui_wait", expect={"all": [save]})["nodes"][0]
    ui.activate(button, condition("dialog", "Notification settings", 0),
                condition("button", "Edit notifications", enabled=True))
    if inspector:
        exit_view = inspector.snapshot(inspect=True, limit=512)
        excluded = sum(row["reason"] == "exclude_subtree" for row in exit_view["layout"])
        print(f"Excluded roots in exit sample {excluded}")
    ui.call("ui_wait", expect={"all": [condition("text", "Notification settings saved")]})
    print(f"Dialog saved at {home['surface']['width']} logical px")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--bridge", required=True)
    parser.add_argument("--check-inspector", action="store_true")
    target = parser.add_mutually_exclusive_group(required=True)
    target.add_argument("socket", nargs="?")
    target.add_argument("--port", type=int)
    args = parser.parse_args()
    endpoint = args.socket if args.port is None else args.port
    ui = Client(args.bridge, endpoint)
    try:
        inspector = Client(args.bridge, endpoint, True) if args.check_inspector else None
        try:
            exercise(ui, inspector)
        finally:
            if inspector:
                inspector.close()
    finally:
        ui.close()


if __name__ == "__main__":
    main()
