# Build the same as the CI
FROM ubuntu:24.04
RUN apt-get update && apt-get install -y \
  build-essential imagemagick libfreetype6-dev libjpeg-dev libpng-dev pkg-config \
  gcc-arm-none-eabi binutils-arm-none-eabi ca-certificates git python3

ENV ALPHA_BUILD=1
