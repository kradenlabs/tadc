FROM gcc:14-bookworm AS build
WORKDIR /src
COPY TADC.cpp Wire.h ServerSim.h ./
RUN g++ -std=c++17 -O2 -ffunction-sections -Wl,--gc-sections -DTADC_SERVER -static-libstdc++ -static-libgcc TADC.cpp -o tadc-world
FROM node:24-bookworm-slim
WORKDIR /app
COPY --from=build /src/tadc-world ./
COPY server.cjs admin.js admin.cjs admin.html ./
ENV TADC_BIND=0.0.0.0
USER node
EXPOSE 10000
CMD ["node","server.cjs"]
