---
name: inspect-game
description: Inspect OpenCity state using Unreal MCP tools and report findings with evidence. Use for actor, asset, class, level, and runtime inspection tasks.
argument-hint: what to inspect
user-invocable: true
---

# Inspect Game

Use Unreal MCP inspection tools to gather project/runtime facts and report clearly.

## Scope
- Actor details
- Blueprint/class metadata
- Components and properties
- Level summary and scene stats
- Runtime reports when available

## Procedure
1. Clarify target object or domain:
   actor, class, blueprint, level, world stats
2. Query via Unreal MCP inspect actions appropriate to target
3. Collect only evidence-backed facts
4. Return concise findings and unknowns

## Reporting format
1. Request interpreted
2. Evidence gathered
3. Findings
4. Gaps or ambiguities
5. Recommended next query or command

## Guardrails
- No destructive edits during inspect
- No assumptions without tool evidence
- If editor or bridge is unavailable, state blocker explicitly and provide exact recovery step
