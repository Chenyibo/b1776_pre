#!/bin/bash
NAMESPACE="${1:-codebase_b1776_app}"
docker build -t "$NAMESPACE" .