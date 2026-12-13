.PHONY: all backend frontend package clean

all: backend frontend

backend:
	$(MAKE) -C backend clean all

frontend:
	$(MAKE) -C frontend clean package

package: frontend

clean:
	$(MAKE) -C backend clean
	$(MAKE) -C frontend clean
