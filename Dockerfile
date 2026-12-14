FROM gcc:13-bookworm

WORKDIR /app

COPY backend ./backend
COPY data ./data
COPY frontend ./frontend
COPY Makefile ./Makefile

RUN make && chmod -R a+rwX /app/data

EXPOSE 8080

CMD ["./library_server", "8080", "data", "frontend"]
