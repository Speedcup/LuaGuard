FROM ubuntu:latest
LABEL authors="Thorben"

ENTRYPOINT ["top", "-b"]