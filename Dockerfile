# Development environment for C project
FROM ubuntu:22.04

# Install build tools and dependencies
RUN apt-get update && \
    apt-get install -y \
    clang \
    make \
    ffmpeg \
    && rm -rf /var/lib/apt/lists/*

# Set working directory
WORKDIR /workspace

# Copy source files
COPY . /workspace/

# Default to bash shell
CMD ["/bin/bash"]